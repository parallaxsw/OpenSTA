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

#include <tcl.h>

#include <string_view>

#include "ArcDelayCalc.hh"
#include "StringUtil.hh"

namespace sta {

#if TCL_MAJOR_VERSION < 9
    using Tcl_Size = int ;
#endif

StringSeq
tclListStringSeq(Tcl_Obj *source,
                 Tcl_Interp *interp);
StringSeq *
tclListStringSeqPtr(Tcl_Obj *source,
                    Tcl_Interp *interp);
StringSet *
tclListStringSet(Tcl_Obj *source,
                 Tcl_Interp *interp);

void
tclArgError(Tcl_Interp *interp,
            int id,
            const char *msg,
            const char *arg);

void
objectListNext(const char *list,
               const char *type,
               // Return values.
               bool &type_match,
               const char *&next);

// Swig object names are _hexaddress_p_type.
bool
isTclObject(std::string_view name);

// Assumes isTclObject is true.
const char *
tclObjectType(const char *name);

// Tcl command to parse multiple object type args.
//  get_object_args objects clks_var libcells_var libports_var cells_var
//    insts_var ports_var pins_var nets_var edges_var timing_arc_sets_var
// Objects are appended to the variables in the calling proc.
// An empty variable name means the object type is not supported.
int
getObjectArgsCmd(ClientData client_data,
                 Tcl_Interp *interp,
                 int objc,
                 Tcl_Obj *const objv[]);

Tcl_Obj *
tclArcDcalcArg(ArcDcalcArg &gate,
               Tcl_Interp *interp);

ArcDcalcArg
arcDcalcArgTcl(Tcl_Obj *obj,
               Tcl_Interp *interp);

} // namespace sta
