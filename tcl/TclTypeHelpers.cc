// OpenSTA, Static Timing Analyzer
// Copyright (c) 2026, Parallax Software, Inc.
// 
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
// 
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
// GNU General Public License for more details.
// 
// You should have received a copy of the GNU General Public License
// along with this program. If not, see <https://www.gnu.org/licenses/>.
// 
// The origin of this software must not be misrepresented; you must not
// claim that you wrote the original software.
// 
// Altered source versions must be plainly marked as such, and must not be
// misrepresented as being the original software.
// 
// This notice may not be removed or altered from any source distribution.

#include "TclTypeHelpers.hh"

#include <algorithm>
#include <array>
#include <cctype>
#include <string>
#include <string_view>

#include "Format.hh"
#include "Liberty.hh"
#include "Network.hh"
#include "Sta.hh"

namespace sta {

StringSeq
tclListStringSeq(Tcl_Obj *const source,
                 Tcl_Interp *interp)
{
  Tcl_Size argc;
  Tcl_Obj **argv;

  StringSeq seq;
  if (Tcl_ListObjGetElements(interp, source, &argc, &argv) == TCL_OK) {
    for (int i = 0; i < argc; i++) {
      Tcl_Size length;
      const char *arg = Tcl_GetStringFromObj(argv[i], &length);
      seq.emplace_back(arg);
    }
  }
  return seq;
}

StringSeq *
tclListStringSeqPtr(Tcl_Obj *const source,
                    Tcl_Interp *interp)
{
  Tcl_Size argc;
  Tcl_Obj **argv;

  if (Tcl_ListObjGetElements(interp, source, &argc, &argv) == TCL_OK) {
    StringSeq *seq = new StringSeq;
    for (int i = 0; i < argc; i++) {
      Tcl_Size length;
      const char *arg = Tcl_GetStringFromObj(argv[i], &length);
      seq->emplace_back(arg);
    }
    return seq;
  }
  else
    return nullptr;
}

StringSet *
tclListStringSet(Tcl_Obj *const source,
                 Tcl_Interp *interp)
{
  Tcl_Size argc;
  Tcl_Obj **argv;

  if (Tcl_ListObjGetElements(interp, source, &argc, &argv) == TCL_OK) {
    StringSet *set = new StringSet;
    for (int i = 0; i < argc; i++) {
      Tcl_Size length;
      const char *arg = Tcl_GetStringFromObj(argv[i], &length);
      set->insert(arg);
    }
    return set;
  }
  else
    return nullptr;
}

void
tclArgError(Tcl_Interp *interp,
            int id,
            const char *msg,
            const char *arg)
{
  // Swig does not add try/catch around arg parsing so this cannot use Report::error.
  try {
    Sta::sta()->report()->error(id, msg, arg);
  } catch (const std::exception &e) {
    Tcl_SetResult(interp, const_cast<char*>(e.what()), TCL_VOLATILE);
  }
}

////////////////////////////////////////////////////////////////

bool
isTclObject(std::string_view name)
{
  constexpr size_t type_index = 1 + sizeof(void*) * 2;
  auto is_address_char = [] (unsigned char ch) {
    return std::isxdigit(ch) != 0;
  };
  auto is_type_char = [] (unsigned char ch) {
    return std::isalnum(ch) || ch == '_';
  };
  return name.size() >= type_index + 3
    && name[0] == '_'
    && name.substr(type_index, 3) == "_p_"
    && std::all_of(name.begin() + 1, name.begin() + type_index, is_address_char)
    && std::all_of(name.begin() + type_index + 3, name.end(), is_type_char);
}

const char *
tclObjectType(const char *name)
{
  return &name[1 + sizeof(void*) * 2 + 3];
}

////////////////////////////////////////////////////////////////

struct ObjectArgType
{
  std::string_view type;
  // Command to find objects by name.
  const char *find_cmd;
};

// get_object_args variable arguments.
// This is also the search order for object names.
static constexpr std::array<ObjectArgType, 10> object_arg_types{{
  {"Clock", "sta::get_clocks -quiet"},
  {"LibertyCell", "sta::get_lib_cells -quiet"},
  {"LibertyPort", "sta::get_lib_pins -quiet"},
  {"Cell", "sta::find_cells_matching"},
  {"Instance", "sta::get_cells -quiet"},
  {"Port", "sta::get_ports -quiet"},
  {"Pin", "sta::get_pins -quiet"},
  {"Net", "sta::get_nets -quiet"},
  {"Edge", nullptr},
  {"TimingArcSet", nullptr}
}};

class ObjectArgs
{
public:
  ObjectArgs(Tcl_Interp *interp);
  ~ObjectArgs();
  void getVars(Tcl_Obj *const vars[]);
  int setVars(Tcl_Obj *const vars[]);
  int parseObjects(Tcl_Obj *objects);

private:
  int parseObject(Tcl_Obj *obj);
  int appendObject(Tcl_Obj *obj,
                   std::string_view type);
  int findObjects(Tcl_Obj *name);
  int eval(Tcl_Obj *cmd);
  int warn(int id,
           const std::string &msg);
  int error(int id,
            const std::string &msg);

  Tcl_Interp *interp_;
  // Object lists indexed by object_arg_types, null if the type is unsupported.
  std::array<Tcl_Obj*, object_arg_types.size()> lists_{};
};

ObjectArgs::ObjectArgs(Tcl_Interp *interp) :
  interp_(interp)
{
}

ObjectArgs::~ObjectArgs()
{
  for (Tcl_Obj *list : lists_) {
    if (list)
      Tcl_DecrRefCount(list);
  }
}

void
ObjectArgs::getVars(Tcl_Obj *const vars[])
{
  for (size_t i = 0; i < lists_.size(); i++) {
    if (Tcl_GetString(vars[i])[0] != '\0') {
      Tcl_Obj *value = Tcl_ObjGetVar2(interp_, vars[i], nullptr, 0);
      lists_[i] = value ? Tcl_DuplicateObj(value) : Tcl_NewListObj(0, nullptr);
      Tcl_IncrRefCount(lists_[i]);
    }
  }
}

int
ObjectArgs::setVars(Tcl_Obj *const vars[])
{
  int result = TCL_OK;
  for (size_t i = 0; result == TCL_OK && i < lists_.size(); i++) {
    if (lists_[i]
        && Tcl_ObjSetVar2(interp_, vars[i], nullptr, lists_[i],
                          TCL_LEAVE_ERR_MSG) == nullptr)
      result = TCL_ERROR;
  }
  if (result == TCL_OK)
    Tcl_ResetResult(interp_);
  return result;
}

int
ObjectArgs::parseObjects(Tcl_Obj *objects)
{
  // Copy backslashes that are removed by list parsing.
  std::string_view objects_str = Tcl_GetString(objects);
  if (objects_str.find('\\') != std::string_view::npos) {
    std::string escaped;
    for (char ch : objects_str) {
      escaped += ch;
      if (ch == '\\')
        escaped += ch;
    }
    objects = Tcl_NewStringObj(escaped.c_str(), escaped.size());
  }
  Tcl_IncrRefCount(objects);
  Tcl_Size count = 0;
  int result = Tcl_ListObjLength(interp_, objects, &count);
  for (Tcl_Size i = 0; result == TCL_OK && i < count; i++) {
    Tcl_Obj *obj;
    result = Tcl_ListObjIndex(interp_, objects, i, &obj);
    if (result == TCL_OK) {
      Tcl_IncrRefCount(obj);
      result = parseObject(obj);
      Tcl_DecrRefCount(obj);
    }
  }
  Tcl_DecrRefCount(objects);
  return result;
}

int
ObjectArgs::parseObject(Tcl_Obj *obj)
{
  int result;
  const char *name = Tcl_GetString(obj);
  if (isTclObject(name))
    result = appendObject(obj, tclObjectType(name));
  else {
    Tcl_Size length;
    result = Tcl_ListObjLength(interp_, obj, &length);
    if (result == TCL_OK) {
      if (length > 1)
        result = parseObjects(obj);
      else if (name[0] != '\0')
        result = findObjects(obj);
    }
  }
  return result;
}

int
ObjectArgs::appendObject(Tcl_Obj *obj,
                         std::string_view type)
{
  Tcl_Obj *list = nullptr;
  for (size_t i = 0; i < lists_.size(); i++) {
    if (type == object_arg_types[i].type)
      list = lists_[i];
  }
  return list
    ? Tcl_ListObjAppendElement(interp_, list, obj)
    : error(100, sta::format("unsupported object type {}.", type));
}

int
ObjectArgs::findObjects(Tcl_Obj *name)
{
  int result = TCL_OK;
  bool found = false;
  for (size_t i = 0; result == TCL_OK && !found && i < lists_.size(); i++) {
    const ObjectArgType &arg_type = object_arg_types[i];
    if (lists_[i] && arg_type.find_cmd) {
      Tcl_Obj *cmd = Tcl_NewStringObj(arg_type.find_cmd, -1);
      Tcl_ListObjAppendElement(interp_, cmd, name);
      if (arg_type.type == "Cell") {
        // regexp, nocase
        Tcl_ListObjAppendElement(interp_, cmd, Tcl_NewBooleanObj(false));
        Tcl_ListObjAppendElement(interp_, cmd, Tcl_NewBooleanObj(false));
      }
      result = eval(cmd);
      if (result == TCL_OK) {
        Tcl_Obj *matches = Tcl_GetObjResult(interp_);
        Tcl_Size match_count = 0;
        result = Tcl_ListObjLength(interp_, matches, &match_count);
        if (match_count > 0) {
          result = Tcl_ListObjAppendList(interp_, lists_[i], matches);
          found = true;
        }
      }
    }
  }
  if (result == TCL_OK && !found)
    result = warn(101, sta::format("object '{}' not found.", Tcl_GetString(name)));
  return result;
}

int
ObjectArgs::eval(Tcl_Obj *cmd)
{
  Tcl_IncrRefCount(cmd);
  int result = Tcl_EvalObjEx(interp_, cmd, TCL_EVAL_DIRECT);
  Tcl_DecrRefCount(cmd);
  return result;
}

// Use the tcl commands to get the file name and line number.
int
ObjectArgs::warn(int id,
                 const std::string &msg)
{
  Tcl_Obj *words[] = {Tcl_NewStringObj("sta::sta_warn", -1),
                      Tcl_NewIntObj(id),
                      Tcl_NewStringObj(msg.c_str(), -1)};
  return eval(Tcl_NewListObj(3, words));
}

int
ObjectArgs::error(int id,
                  const std::string &msg)
{
  Tcl_Obj *words[] = {Tcl_NewStringObj("sta::sta_error", -1),
                      Tcl_NewIntObj(id),
                      Tcl_NewStringObj(msg.c_str(), -1)};
  return eval(Tcl_NewListObj(3, words));
}

int
getObjectArgsCmd(ClientData,
                 Tcl_Interp *interp,
                 int objc,
                 Tcl_Obj *const objv[])
{
  int result = TCL_ERROR;
  if (static_cast<size_t>(objc) == object_arg_types.size() + 2) {
    ObjectArgs object_args(interp);
    Tcl_Obj *const *vars = &objv[2];
    object_args.getVars(vars);
    if (object_args.parseObjects(objv[1]) == TCL_OK)
      result = object_args.setVars(vars);
  }
  else
    Tcl_WrongNumArgs(interp, 1, objv,
                     "objects clks_var libcells_var libports_var cells_var"
                     " insts_var ports_var pins_var nets_var edges_var"
                     " timing_arc_sets_var");
  return result;
}

////////////////////////////////////////////////////////////////

Tcl_Obj *
tclArcDcalcArg(ArcDcalcArg &gate,
               Tcl_Interp *interp)
{
  Sta *sta = Sta::sta();
  const Network *network = sta->network();
  const Instance *drvr = network->instance(gate.drvrPin());
  const TimingArc *arc = gate.arc();

  Tcl_Obj *list = Tcl_NewListObj(0, nullptr);
  Tcl_Obj *obj;

  std::string inst_name = network->pathName(drvr);
  obj = Tcl_NewStringObj(inst_name.data(), inst_name.size());
  Tcl_ListObjAppendElement(interp, list, obj);

  const std::string &from_name = arc->from()->name();
  obj = Tcl_NewStringObj(from_name.c_str(), from_name.size());
  Tcl_ListObjAppendElement(interp, list, obj);

  const std::string from_edge(arc->fromEdge()->to_string());
  obj = Tcl_NewStringObj(from_edge.c_str(), from_edge.size());
  Tcl_ListObjAppendElement(interp, list, obj);

  const std::string to_name = arc->to()->name();
  obj = Tcl_NewStringObj(to_name.c_str(), to_name.size());
  Tcl_ListObjAppendElement(interp, list, obj);

  const std::string to_edge(arc->toEdge()->to_string());
  obj = Tcl_NewStringObj(to_edge.c_str(), to_edge.size());
  Tcl_ListObjAppendElement(interp, list, obj);

  std::string input_delay = delayAsString(gate.inputDelay(), sta);
  obj = Tcl_NewStringObj(input_delay.c_str(), input_delay.size());
  Tcl_ListObjAppendElement(interp, list, obj);

  return list;
}

ArcDcalcArg
arcDcalcArgTcl(Tcl_Obj *obj,
               Tcl_Interp *interp)
{
  Sta *sta = Sta::sta();
  sta->ensureGraph();
  Tcl_Size list_argc;
  Tcl_Obj **list_argv;
  if (Tcl_ListObjGetElements(interp, obj, &list_argc, &list_argv) == TCL_OK) {
    const char *input_delay = "0.0";
    Tcl_Size length;
    if (list_argc == 6)
      input_delay = Tcl_GetStringFromObj(list_argv[5], &length);
    if (list_argc == 5 || list_argc == 6) {
      return makeArcDcalcArg(Tcl_GetStringFromObj(list_argv[0], &length),
                             Tcl_GetStringFromObj(list_argv[1], &length),
                             Tcl_GetStringFromObj(list_argv[2], &length),
                             Tcl_GetStringFromObj(list_argv[3], &length),
                             Tcl_GetStringFromObj(list_argv[4], &length),
                             input_delay, sta);
    }
    else
      sta->report()->warn(2140, "Delay calc arg requires 5 or 6 args.");
  }
  return ArcDcalcArg();
}

} // namespace sta
