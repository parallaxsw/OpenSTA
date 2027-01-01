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

#include "GraphDelayCalc.hh"

#include <array>
#include <cmath>
#include <set>
#include <string_view>
#include <utility>

#include "ArcDelayCalc.hh"
#include "Bfs.hh"
#include "ClkNetwork.hh"
#include "ContainerHelpers.hh"
#include "Debug.hh"
#include "Graph.hh"
#include "InputDrive.hh"
#include "Liberty.hh"
#include "MinMax.hh"
#include "Mode.hh"
#include "Mutex.hh"
#include "NetCaps.hh"
#include "Network.hh"
#include "Parasitics.hh"
#include "PortDirection.hh"
#include "Sdc.hh"
#include "Scene.hh"
#include "SearchPred.hh"
#include "search/Sim.hh"
#include "Stats.hh"
#include "TimingArc.hh"
#include "TimingRole.hh"
#include "Variables.hh"
#include "search/Latches.hh"
#include "search/Levelize.hh"

namespace sta {

static const Slew default_slew = 0.0;

static bool
isLeafDriver(const Pin *pin,
             const Network *network);

////////////////////////////////////////////////////////////////

class DcalcPred : public SearchPred
{
public:
  DcalcPred(const StaState *sta);
  bool searchFrom(const Vertex *from_vertex,
                  const Mode *mode) const override;
  bool searchThru(Edge *edge,
                  const Mode *mode) const override;
  bool searchTo(const Vertex *to_vertex,
                const Mode *mode) const override;
};

DcalcPred::DcalcPred(const StaState *sta) :
  SearchPred(sta)
{
}

bool
DcalcPred::searchFrom(const Vertex *from_vertex,
                      const Mode *mode) const
{
  const Pin *from_pin = from_vertex->pin();
  const Sdc *sdc = mode->sdc();
  const Network *network = sta_->network();
  const Sim *sim = mode->sim();
  Net *net = network->net(from_pin);
  return !(sdc->isDisabledConstraint(from_pin)
           || sim->isConstant(from_vertex)
           || (net && (network->isPower(net)
                       || network->isGround(net))));
}

bool
DcalcPred::searchThru(Edge *edge,
                      const Mode *mode) const
{
  const Sdc *sdc = mode->sdc();
  const Variables *variables = sta_->variables();
  const TimingRole *role = edge->role();
  return !(role->isTimingCheck()
           || (role == TimingRole::regSetClr()
               && !variables->presetClrArcsEnabled())
           || sdc->isDisabledConstraint(edge)
           || sdc->isDisabledCondDefault(edge)
           || sta_->isDisabledBidirectInstPath(edge));
}

bool
DcalcPred::searchTo(const Vertex *,
                    const Mode *) const
{
  return true;
}

// Latch D->Q and disabled loop edge delays are found after all slews are known.
static bool
isLatchLoopEdge(const Edge *edge)
{
  return edge->role()->isLatchDtoQ()
    || edge->isDisabledLoop();
}

class DcalcNonLatchPred : public DcalcPred
{
public:
  DcalcNonLatchPred(const StaState *sta);
  bool searchThru(Edge *edge,
                  const Mode *mode) const override;
};

DcalcNonLatchPred::DcalcNonLatchPred(const StaState *sta) :
  DcalcPred(sta)
{
}

bool
DcalcNonLatchPred::searchThru(Edge *edge,
                              const Mode *mode) const
{
  return DcalcPred::searchThru(edge, mode)
    && !isLatchLoopEdge(edge);
}

////////////////////////////////////////////////////////////////

class FindDelays : public VertexVisitor, public StaState
{
public:
  FindDelays(SearchPred *search_pred,
             SearchPred *search_non_latch_pred,
             BfsFwdIterator *iter,
             StaState *sta);
  FindDelays(const FindDelays &find_delays);
  ~FindDelays() override;
  VertexVisitor *copy() const override;
  void copyState(const StaState *sta) override;
  void resetDcalcCount();
  void visit(Vertex *vertex) override;
  void finish(VertexVisitor *visitor) override;
  unsigned edgeCount() const { return dcalc_edge_count_; }
  unsigned checkCount() const { return dcalc_check_count_; }

  void findVertexDelay(Vertex *vertex);
  void initLoadSlews(Vertex *drvr_vertex);
  DrvrLoadSlews loadSlews(const LoadPinIndexMap &load_pin_index_map);
  bool loadSlewChanged(Vertex *load_vertex,
                       DrvrLoadSlews &load_slews_prev,
                       const LoadPinIndexMap &load_pin_index_map);
  bool annotateDelaysSlews(Edge *edge,
                           const TimingArc *arc,
                           ArcDcalcResult &dcalc_result,
                           const LoadPinIndexMap &load_pin_index_map,
                           const Scene *scene,
                           const MinMax *min_max);
  bool annotateDelaySlew(Edge *edge,
                         const TimingArc *arc,
                         const ArcDelay &gate_delay,
                         const Slew &gate_slew,
                         const Scene *scene,
                         const MinMax *min_max);
  // Write slew, using an Sdc annotated slew when one is recorded.
  void annotateVertexSlew(Vertex *vertex,
                          const RiseFall *rf,
                          const Scene *scene,
                          const MinMax *min_max,
                          const Slew &slew);
  bool annotatedSlew(const Vertex *vertex,
                     const RiseFall *rf,
                     const Scene *scene,
                     const MinMax *min_max,
                     Slew &slew) const;
  bool annotatedArcDelay(const Edge *edge,
                         const TimingArc *arc,
                         const Scene *scene,
                         const MinMax *min_max,
                         ArcDelay &delay) const;
  void annotateLoadDelays(Vertex *drvr_vertex,
                          const RiseFall *drvr_rf,
                          ArcDcalcResult &dcalc_result,
                          const LoadPinIndexMap &load_pin_index_map,
                          const ArcDelay &extra_delay,
                          bool merge,
                          const Scene *scene,
                          const MinMax *min_max);
  void annotateLoadDelaySlew(Vertex *drvr_vertex,
                             Edge *wire_edge,
                             const Delay &wire_delay,
                             Vertex *load_vertex,
                             const Slew &load_slew,
                             bool merge,
                             const RiseFall *drvr_rf,
                             const Scene *scene,
                             const MinMax *min_max);
  void findCheckEdgeDelays(Edge *edge);
  void findLatchLoopEdgeDelays(Edge *edge);

protected:
  void seedRootSlew(Vertex *vertex);
  void seedDrvrSlew(Vertex *vertex);
  void seedNoDrvrSlew(Vertex *drvr_vertex,
                      const Pin *drvr_pin,
                      const RiseFall *rf,
                      const Scene *scene,
                      const MinMax *min_max);
  void seedNoDrvrCellSlew(Vertex *drvr_vertex,
                          const Pin *drvr_pin,
                          const RiseFall *rf,
                          const InputDrive *drive,
                          const Scene *scene,
                          const MinMax *min_max);
  void seedLoadSlew(Vertex *vertex);
  void findInputDriverDelay(const LibertyCell *drvr_cell,
                            const Pin *drvr_pin,
                            Vertex *drvr_vertex,
                            const RiseFall *rf,
                            const LibertyPort *from_port,
                            const DriveCellSlews *from_slews,
                            const LibertyPort *to_port,
                            const Scene *scene,
                            const MinMax *min_max);
  LibertyPort *driveCellDefaultFromPort(const LibertyCell *cell,
                                        const LibertyPort *to_port);
  int findPortIndex(const LibertyCell *cell,
                    const LibertyPort *port);
  void findInputArcDelay(const Pin *drvr_pin,
                         Vertex *drvr_vertex,
                         const TimingArc *arc,
                         float from_slew,
                         const Scene *scene,
                         const MinMax *min_max);
  void findDriverDelays(Vertex *drvr_vertex,
                        LoadPinIndexMap &load_pin_index_map);
  void enqueueCheckEdges(Vertex *vertex);
  void enqueueLoopEdges(Vertex *vertex);
  void enqueueLoopEdge(Edge *edge);
  void findDriverDelays1(Vertex *drvr_vertex,
                         MultiDrvrNet *multi_drvr,
                         const LoadPinIndexMap &load_pin_index_map,
                         RiseFallExists &load_slew_set);
  void initSlew(Vertex *vertex);
  void initWireDelays(Vertex *drvr_vertex);
  void initRootSlews(Vertex *vertex);
  void zeroDrvrSlew(Vertex *drvr_vertex,
                    const RiseFall *rf);
  void zeroUnsetLoadSlews(const LoadPinIndexMap &load_pin_index_map,
                          RiseFallExists &load_slew_set);
  bool findDriverEdgeDelays(Vertex *drvr_vertex,
                            const MultiDrvrNet *multi_drvr,
                            Edge *edge,
                            const LoadPinIndexMap &load_pin_index_map,
                            // Return values.
                            RiseFallExists &drvr_slew_set,
                            RiseFallExists &load_slew_set);
  bool findDriverArcDelays(Vertex *drvr_vertex,
                           const MultiDrvrNet *multi_drvr,
                           Edge *edge,
                           const TimingArc *arc,
                           const Scene *scene,
                           const MinMax *min_max,
                           const LoadPinIndexMap &load_pin_index_map);
  ArcDcalcArgSeq makeDcalcArgs(Vertex *drvr_vertex,
                               const MultiDrvrNet *multi_drvr,
                               Edge *edge,
                               const TimingArc *arc,
                               const Scene *scene,
                               const MinMax *min_max);
  // Returns {edge, arc} matching drvr_arc, or {nullptr, nullptr} if none matches.
  std::pair<Edge *, const TimingArc *>
  findParallelEdge(Vertex *vertex,
                   const TimingArc *drvr_arc);

  // From GraphDelayCalc
  SearchPred *search_pred_;
  SearchPred *search_non_latch_pred_;
  BfsFwdIterator *iter_;
  unsigned dcalc_edge_count_ = 0;
  unsigned dcalc_check_count_ = 0;

  friend class GraphDelayCalc;
};


GraphDelayCalc::GraphDelayCalc(StaState *sta) :
  StaState(sta),
  invalid_delays_(graph_),
  search_pred_(new DcalcPred(sta)),
  search_non_latch_pred_(new DcalcNonLatchPred(sta)),
  iter_(new BfsFwdIterator(BfsIndex::dcalc, search_non_latch_pred_, sta)),
  find_delays_(new FindDelays(search_pred_, search_non_latch_pred_, iter_, sta))
{
}

GraphDelayCalc::~GraphDelayCalc()
{
  delete search_pred_;
  delete search_non_latch_pred_;
  delete find_delays_;
  delete iter_;
  deleteMultiDrvrNets();
  delete observer_;
}

void
GraphDelayCalc::deleteMultiDrvrNets()
{
  std::set<MultiDrvrNet*> drvr_nets;
  for (auto [vertex, multi_drvr] : multi_drvr_net_map_)
    // Multiple drvr pins point to the same drvr PinSet,
    // so collect them into a set.
    drvr_nets.insert(multi_drvr);
  multi_drvr_net_map_.clear();
  deleteContents(drvr_nets);
}

void
GraphDelayCalc::copyState(const StaState *sta)
{
  StaState::copyState(sta);
  // Notify sub-components.
  iter_->copyState(sta);
  search_pred_->copyState(sta);
  search_non_latch_pred_->copyState(sta);
  find_delays_->copyState(sta);
}

void
GraphDelayCalc::clear()
{
  delaysInvalid();
}

float
GraphDelayCalc::incrementalDelayTolerance()
{
  return incremental_delay_tolerance_;
}

void
GraphDelayCalc::setIncrementalDelayTolerance(float tol)
{
  incremental_delay_tolerance_ = tol;
}

void
GraphDelayCalc::setObserver(DelayCalcObserver *observer)
{
  delete observer_;
  observer_ = observer;
}

void
GraphDelayCalc::delaysInvalid()
{
  debugPrint(debug_, "delay_calc", 1, "delays invalid");
  delays_exist_ = false;
  delays_seeded_ = false;
  iter_->clear();
  deleteMultiDrvrNets();
  // No need to keep track of incremental updates any more.
  invalid_delays_.clear();
  invalid_check_edges_.clear();
  invalid_latch_loop_edges_.clear();
}

void
GraphDelayCalc::delayInvalid(const Pin *pin)
{
  if (graph_ && delays_exist_) {
    if (network_->isHierarchical(pin)) {
      EdgesThruHierPinIterator edge_iter(pin, network_, graph_);
      while (edge_iter.hasNext()) {
        Edge *edge = edge_iter.next();
        delayInvalid(edge->from(graph_));
      }
    }
    else
      graph_->verticesApply(pin, [this] (Vertex *vertex) {
        delayInvalid(vertex);
      });
  }
}

void
GraphDelayCalc::delayInvalid(Vertex *vertex)
{
  debugPrint(debug_, "delay_calc", 2, "delay invalid {}",
             vertex->to_string(this));
  if (delays_exist_) {
    invalid_delays_.insert(vertex);
    MultiDrvrNet *multi_drvr = multiDrvrNet(vertex);
    if (multi_drvr) {
      // The net drivers and loads may have changed, so invalidate all of the
      // drivers and let delay calculation remake the MultiDrvrNet.
      for (Vertex *drvr_vertex : multi_drvr->drvrs()) {
        multi_drvr_net_map_.erase(drvr_vertex);
        invalid_delays_.insert(drvr_vertex);
      }
      delete multi_drvr;
    }
  }
}

void
GraphDelayCalc::levelsChangedBefore()
{
  delaysInvalid();
}

void
GraphDelayCalc::levelChangedBefore(Vertex *vertex)
{
  iter_->remove(vertex);
  delayInvalid(vertex);
}

void
GraphDelayCalc::deleteVertexBefore(Vertex *vertex)
{
  iter_->deleteVertexBefore(vertex);
  // Invalidate the other drivers on multi-driver nets.
  delayInvalid(vertex);
  invalid_delays_.erase(vertex);
}

void
GraphDelayCalc::findDelays()
{
  findDelays(Graph::vertex_level_max);
}

// The logical structure of incremental delay calculation closely
// resembles the incremental search arrival time algorithm
// (Search::findArrivals).
void
GraphDelayCalc::findDelays(Level level)
{
  Stats stats(debug_, report_);
  debugPrint(debug_, "delay_calc", 1, "find delays to level {}", level);
  if (!delays_seeded_) {
    iter_->clear();
    seedRootSlews();
    delays_seeded_ = true;
  }
  else
    iter_->ensureSize();
  if (delays_exist_)
    seedInvalidDelays();

  find_delays_->resetDcalcCount();
  if (!iter_->empty())
    iter_->visitParallel(level, find_delays_);
  if (observer_ && find_delays_->edgeCount() > 0)
    observer_->delaysChanged();

  // Timing checks require slews at both ends of the arc,
  // so find their delays after all slews are known.
  for (Edge *check_edge : invalid_check_edges_)
    find_delays_->findCheckEdgeDelays(check_edge);
  invalid_check_edges_.clear();

  for (Edge *edge : invalid_latch_loop_edges_)
    find_delays_->findLatchLoopEdgeDelays(edge);
  invalid_latch_loop_edges_.clear();

  delays_exist_ = true;
  debugPrint(debug_, "dcalc_count", 1, "found {} edge delays",
             find_delays_->edgeCount());
  debugPrint(debug_, "dcalc_count", 1, "found {} check delays",
             find_delays_->checkCount());
  stats.report("Delay calc");
}

void
GraphDelayCalc::seedInvalidDelays()
{
  for (Vertex *vertex : invalid_delays_)
    iter_->enqueue(vertex);
  invalid_delays_.clear();
}

void
GraphDelayCalc::seedRootSlews()
{
  for (Vertex *vertex : levelize_->roots())
    find_delays_->seedRootSlew(vertex);
}

// Delay calculation propagates slews from a bidirect driver
// to the bidirect port and back through the bidirect driver when
// sta_bidirect_inst_paths_enabled_ is true.
bool
GraphDelayCalc::bidirectDrvrSlewFromLoad(const Pin *pin) const
{
  return variables_->bidirectInstPathsEnabled()
    && network_->direction(pin)->isBidirect()
    && network_->isTopLevelPort(pin);
}

void
GraphDelayCalc::findDelays(Vertex *drvr_vertex)
{
  iter_->ensureSize();
  find_delays_->findVertexDelay(drvr_vertex);
  if (observer_)
    observer_->delaysChanged();
}

MultiDrvrNet *
GraphDelayCalc::findMultiDrvrNet(Vertex *drvr_vertex)
{
  // Avoid locking for single driver nets.
  if (hasMultiDrvrs(drvr_vertex)) {
    LockGuard lock(multi_drvr_lock_);
    MultiDrvrNet *multi_drvr = multiDrvrNet(drvr_vertex);
    if (multi_drvr)
      return multi_drvr;
    multi_drvr = makeMultiDrvrNet(drvr_vertex);
    return multi_drvr;
  }
  return nullptr;
}

bool
GraphDelayCalc::hasMultiDrvrs(Vertex *drvr_vertex)
{
  Vertex *load_vertex = firstLoad(drvr_vertex);
  if (load_vertex) {
    int drvr_count = 0;
    VertexInEdgeIterator edge_iter(load_vertex, graph_);
    while (edge_iter.hasNext()) {
      Edge *edge = edge_iter.next();
      if (edge->isWire()) {
        Vertex *drvr = edge->from(graph_);
        if (isLeafDriver(drvr->pin(), network_))
          drvr_count++;
      }
      if (drvr_count > 1)
        return true;
    }
    return false;
  }
  return false;
}

static bool
isLeafBidirectLoad(const Pin *pin,
                   const Network *network)
{
  const PortDirection *dir = network->direction(pin);
  const Instance *inst = network->instance(pin);
  return network->isLeaf(inst) && dir->isBidirect();
}

Vertex *
GraphDelayCalc::firstLoad(Vertex *drvr_vertex)
{
  VertexOutEdgeIterator edge_iter(drvr_vertex, graph_);
  while (edge_iter.hasNext()) {
    Edge *wire_edge = edge_iter.next();
    Vertex *to = wire_edge->to(graph_);
    if (wire_edge->isWire()
        && !isLeafBidirectLoad(to->pin(), network_))
      return to;
  }
  return nullptr;
}

static bool
isLeafDriver(const Pin *pin,
             const Network *network)
{
  const PortDirection *dir = network->direction(pin);
  const Instance *inst = network->instance(pin);
  return network->isLeaf(inst) && dir->isAnyOutput();
}

MultiDrvrNet *
GraphDelayCalc::multiDrvrNet(const Vertex *drvr_vertex) const
{
  return findKey(multi_drvr_net_map_, drvr_vertex);
}

MultiDrvrNet *
GraphDelayCalc::makeMultiDrvrNet(Vertex *drvr_vertex)
{
  Vertex *load_vertex = firstLoad(drvr_vertex);
  if (load_vertex) {
    debugPrint(debug_, "dcalc_multi_drvr", 1, "multi-driver net");
    MultiDrvrNet *multi_drvr = new MultiDrvrNet;
    VertexSeq &drvr_vertices = multi_drvr->drvrs();
    Level max_drvr_level = 0;
    Vertex *max_drvr = nullptr;
    VertexInEdgeIterator edge_iter(load_vertex, graph_);
    while (edge_iter.hasNext()) {
      Edge *edge = edge_iter.next();
      if (edge->isWire()) {
        Vertex *drvr = edge->from(graph_);
        const Pin *drvr_pin = drvr->pin();
        if (isLeafDriver(drvr_pin, network_)) {
          debugPrint(debug_, "dcalc_multi_drvr", 1, " {} {}",
                     sdc_network_->pathName(drvr_pin),
                     network_->direction(drvr_pin)->name());
          multi_drvr_net_map_[drvr] = multi_drvr;
          drvr_vertices.push_back(drvr);
          Level drvr_level = drvr->level();
          if (max_drvr == nullptr
              || drvr_level > max_drvr_level) {
            max_drvr = drvr;
            max_drvr_level = drvr_level;
          }
        }
      }
    }
    multi_drvr->setDcalcDrvr(max_drvr);
    multi_drvr->findCaps(this);
    return multi_drvr;
  }
  report_->critical(1101, "mult_drvr missing load.");
  return nullptr;
}

// External API.
void
GraphDelayCalc::findDriverArcDelays(Vertex *drvr_vertex,
                                    Edge *edge,
                                    const TimingArc *arc,
                                    const Scene *scene,
                                    const MinMax *min_max,
                                    ArcDelayCalc *)
{
  MultiDrvrNet *multi_drvr = multiDrvrNet(drvr_vertex);
  const LoadPinIndexMap load_pin_index_map = makeLoadPinIndexMap(drvr_vertex);
  find_delays_->findDriverArcDelays(drvr_vertex, multi_drvr, edge, arc, scene,
                                    min_max, load_pin_index_map);
}

static TimingArc *
wireTimingArc(const RiseFall *rf)
{
  int arc_index = TimingArcSet::wireArcIndex(rf);
  return TimingArcSet::wireTimingArcSet()->findTimingArc(arc_index);
}

LoadPinIndexMap
GraphDelayCalc::makeLoadPinIndexMap(Vertex *drvr_vertex)
{
  LoadPinIndexMap load_pin_index_map(network_);
  size_t load_idx = 0;
  VertexOutEdgeIterator edge_iter(drvr_vertex, graph_);
  while (edge_iter.hasNext()) {
    Edge *wire_edge = edge_iter.next();
    if (wire_edge->isWire()) {
      Vertex *load_vertex = wire_edge->to(graph_);
      const Pin *load_pin = load_vertex->pin();
      load_pin_index_map[load_pin] = load_idx;
      load_idx++;
    }
  }
  return load_pin_index_map;
}

// External
float
GraphDelayCalc::loadCap(const Pin *drvr_pin,
                        const Scene *scene,
                        const MinMax *min_max) const
{
  float load_cap = min_max->initValue();
  for (const RiseFall *drvr_rf : RiseFall::range()) {
    float cap = loadCap(drvr_pin, drvr_rf, scene, min_max);
    load_cap = min_max->minMax(cap, load_cap);
  }
  arc_delay_calc_->finishDrvrPin();
  return load_cap;
}

// External
float
GraphDelayCalc::loadCap(const Pin *drvr_pin,
                        const RiseFall *rf,
                        const Scene *scene,
                        const MinMax *min_max) const
{
  float pin_cap, wire_cap;
  loadCap(drvr_pin, rf, scene, min_max, pin_cap, wire_cap);
  return pin_cap + wire_cap;
}

// External
void
GraphDelayCalc::loadCap(const Pin *drvr_pin,
                        const RiseFall *rf,
                        const Scene *scene,
                        const MinMax *min_max,
                        float &pin_cap,
                        float &wire_cap) const
{
  MultiDrvrNet *multi_drvr = nullptr;
  if (graph_) {
    Vertex *drvr_vertex = graph_->pinDrvrVertex(drvr_pin);
    multi_drvr = multiDrvrNet(drvr_vertex);
  }
  const Parasitic *parasitic;
  parasiticLoad(drvr_pin, rf, scene, min_max, multi_drvr, arc_delay_calc_,
                pin_cap, wire_cap, parasitic);
  arc_delay_calc_->finishDrvrPin();
}

float
GraphDelayCalc::loadCap(const Pin *drvr_pin,
                        const RiseFall *rf,
                        const Scene *scene,
                        const MinMax *min_max,
                        ArcDelayCalc *arc_delay_calc) const
{
  const Parasitic *parasitic;
  float pin_cap,  wire_cap;
  parasiticLoad(drvr_pin, rf, scene, min_max, nullptr, arc_delay_calc,
                pin_cap, wire_cap, parasitic);
  return pin_cap + wire_cap;
}

void
GraphDelayCalc::parasiticLoad(const Pin *drvr_pin,
                              const RiseFall *rf,
                              const Scene *scene,
                              const MinMax *min_max,
                              const MultiDrvrNet *multi_drvr,
                              ArcDelayCalc *arc_delay_calc,
                              // Return values.
                              float &load_cap,
                              const Parasitic *&parasitic) const
{
  float pin_cap,  wire_cap;
  parasiticLoad(drvr_pin, rf, scene, min_max, multi_drvr, arc_delay_calc,
                pin_cap, wire_cap, parasitic);
  load_cap = pin_cap + wire_cap;
}

void
GraphDelayCalc::parasiticLoad(const Pin *drvr_pin,
                              const RiseFall *rf,
                              const Scene *scene,
                              const MinMax *min_max,
                              const MultiDrvrNet *multi_drvr,
                              ArcDelayCalc *arc_delay_calc,
                              // Return values.
                              float &pin_cap,
                              float &wire_cap,
                              const Parasitic *&parasitic) const
{
  Parasitics *parasitics = scene->parasitics(min_max);
  bool has_net_load;
  float fanout;
  netCaps(drvr_pin, rf, scene, min_max, multi_drvr,
          pin_cap, wire_cap, fanout, has_net_load);

  parasitic = arc_delay_calc->findParasitic(drvr_pin, rf, scene, min_max);
  // set_load net has precedence over parasitics.
  if (!has_net_load && parasitic) {
    if (parasitics->isParasiticNetwork(parasitic))
      wire_cap += parasitics->capacitance(parasitic);
    else {
      // PiModel includes both pin and external caps.
      float parasitic_cap = parasitics->capacitance(parasitic);
      if (parasitic_cap >= pin_cap)
        wire_cap = parasitic_cap - pin_cap;
      else {
        wire_cap = 0.0;
        // Ignore parasitic if pin cap is greater.
        parasitic = nullptr;
      }
    }
  }
}

void
GraphDelayCalc::netCaps(const Pin *drvr_pin,
                        const RiseFall *rf,
                        const Scene *scene,
                        const MinMax *min_max,
                        // Return values.
                        float &pin_cap,
                        float &wire_cap,
                        float &fanout,
                        bool &has_net_load) const
{
  MultiDrvrNet *multi_drvr = nullptr;
  if (graph_) {
    Vertex *drvr_vertex = graph_->pinDrvrVertex(drvr_pin);
    multi_drvr = multiDrvrNet(drvr_vertex);
  }
  netCaps(drvr_pin, rf, scene, min_max, multi_drvr,
          pin_cap, wire_cap, fanout, has_net_load);
}

void
GraphDelayCalc::netCaps(const Pin *drvr_pin,
                        const RiseFall *rf,
                        const Scene *scene,
                        const MinMax *min_max,
                        const MultiDrvrNet *multi_drvr,
                        // Return values.
                        float &pin_cap,
                        float &wire_cap,
                        float &fanout,
                        bool &has_net_load) const
{
  if (multi_drvr)
    multi_drvr->netCaps(rf, scene, min_max,
                        pin_cap, wire_cap, fanout, has_net_load);
  else {
    const Sdc *sdc = scene->sdc();
    // Find pin and external pin/wire capacitance.
    sdc->connectedCap(drvr_pin, rf, scene, min_max,
                       pin_cap, wire_cap, fanout, has_net_load);
  }
}

Slew
GraphDelayCalc::edgeFromSlew(const Vertex *from_vertex,
                             const RiseFall *from_rf,
                             const Edge *edge,
                             const Scene *scene,
                             const MinMax *min_max)
{
  return edgeFromSlew(from_vertex, from_rf, edge->role(), scene, min_max);
}

// Use clock slew for register/latch clk->q edges.
Slew
GraphDelayCalc::edgeFromSlew(const Vertex *from_vertex,
                             const RiseFall *from_rf,
                             const TimingRole *role,
                             const Scene *scene,
                             const MinMax *min_max)
{
  const ClkNetwork *clk_network = scene->mode()->clkNetwork();
  if (role->genericRole() == TimingRole::regClkToQ()
      && clk_network->isIdealClock(from_vertex))
    return clk_network->idealClkSlew(from_vertex->pin(), from_rf, min_max);
  else {
    DcalcAPIndex ap_index = scene->dcalcAnalysisPtIndex(min_max);
    return graph_->slew(from_vertex, from_rf, ap_index);
  }
}

// Use clock slew for timing check clock edges.
Slew
GraphDelayCalc::checkEdgeClkSlew(const Vertex *from_vertex,
                                 const RiseFall *from_rf,
                                 const Scene *scene,
                                 const MinMax *min_max)
{
  const ClkNetwork *clk_network = scene->mode()->clkNetwork();
  if (clk_network->isIdealClock(from_vertex))
    return clk_network->idealClkSlew(from_vertex->pin(), from_rf,
                                      scene->checkClkSlewMinMax(min_max));
  else 
    return graph_->slew(from_vertex, from_rf,
                        scene->checkClkSlewIndex(min_max));
}

////////////////////////////////////////////////////////////////

std::string
GraphDelayCalc::reportDelayCalc(const Edge *edge,
                                const TimingArc *arc,
                                const Scene *scene,
                                const MinMax *min_max,
                                int digits)
{
  Vertex *from_vertex = edge->from(graph_);
  Vertex *to_vertex = edge->to(graph_);
  Pin *to_pin = to_vertex->pin();
  const TimingRole *role = arc->role();
  const Instance *inst = network_->instance(to_pin);
  const TimingArcSet *arc_set = edge->timingArcSet();
  std::string result;
  const RiseFall *from_rf = arc->fromEdge()->asRiseFall();
  const RiseFall *to_rf = arc->toEdge()->asRiseFall();
  if (from_rf && to_rf) {
    const LibertyPort *related_out_port = arc_set->relatedOut();
    const Pin *related_out_pin = nullptr;
    if (related_out_port)
      related_out_pin = network_->findPin(inst, related_out_port);
    float related_out_cap = 0.0;
    if (related_out_pin)
      related_out_cap = loadCap(related_out_pin, to_rf, scene, min_max, arc_delay_calc_);
    if (role->isTimingCheck()) {
      const Slew &from_slew = checkEdgeClkSlew(from_vertex, from_rf, scene, min_max);
      DcalcAPIndex slew_index = scene->dcalcAnalysisPtIndex(min_max);
      const Slew to_slew = graph_->slew(to_vertex, to_rf, slew_index);
      const ClkNetwork *clk_network = scene->mode()->clkNetwork();
      bool from_ideal_clk = clk_network->isIdealClock(from_vertex);
      std::string_view from_slew_annotation =
          from_ideal_clk ? std::string_view(" (ideal clock)") : std::string_view{};
      result = arc_delay_calc_->reportCheckDelay(to_pin, arc, from_slew,
                                                 from_slew_annotation, to_slew,
                                                 related_out_cap, scene, min_max, digits);
    }
    else {
      const Slew from_slew = edgeFromSlew(from_vertex, from_rf, edge, scene, min_max);
      const Parasitic *to_parasitic;
      float load_cap;
      parasiticLoad(to_pin, to_rf, scene, min_max, nullptr, arc_delay_calc_,
                    load_cap, to_parasitic);
      const LoadPinIndexMap load_pin_index_map = makeLoadPinIndexMap(to_vertex);
      result = arc_delay_calc_->reportGateDelay(to_pin, arc, from_slew, load_cap,
                                                to_parasitic, load_pin_index_map,
                                                scene, min_max, digits);
    }
    arc_delay_calc_->finishDrvrPin();
  }
  return result;
}

////////////////////////////////////////////////////////////////

std::optional<float>
GraphDelayCalc::minPeriod(const Pin *pin,
                          const Scene *scene)
{
  bool exists = false;
  float min_period = MinMax::min()->initValue();
  const MinMax *min_max = MinMax::max();
  const DcalcAPIndex dcalc_ap_index = scene->dcalcAnalysisPtIndex(min_max);
  const Mode *mode = scene->mode();
  const Sdc *sdc = mode->sdc();
  const Sim *sim = mode->sim();
  Vertex *vertex = graph_->pinLoadVertex(pin);
  // Look for a period timing arc from/to the pin.
  if (vertex) {
    VertexOutEdgeIterator edges(vertex, graph_);
    while (edges.hasNext()) {
      Edge *edge = edges.next();
      if (edge->role() == TimingRole::period()
          && !sim->isDisabledCond(edge)
          && !sdc->isDisabledConstraint(edge)) {
        // The clock period must satisfy every enabled check.
        for (const TimingArc *arc : edge->timingArcSet()->arcs()) {
          float period = delayAsFloat(graph_->arcDelay(edge, arc, dcalc_ap_index));
          if (!exists
              || period > min_period) {
            min_period = period;
            exists = true;
          }
        }
      }
    }
  }

  auto pin_min_period = pinMinPeriod(pin, scene);
  if (pin_min_period
      && (!exists
          || *pin_min_period < min_period))
    return *pin_min_period;
  else if (exists)
    return min_period;
  else
    return std::nullopt;
}

std::optional<float>
GraphDelayCalc::pinMinPeriod(const Pin *pin,
                             const Scene *scene)
{
  // Liberty port min_period attribute.
  LibertyPort *link_port = network_->libertyPort(pin);
  if (link_port) {
    const MinMax *min_max = MinMax::max();
    LibertyPort *port = link_port->scenePort(scene, min_max);
    Instance *inst = network_->instance(pin);
    const Sdc *sdc = scene->mode()->sdc();
    OperatingConditions *op_cond = sdc->operatingConditions(min_max);
    const Pvt *pvt = inst ? sdc->pvt(inst, min_max) : nullptr;
    float min_period = 0.0;
    bool exists = false;
    port->minPeriod(op_cond, pvt, min_period, exists);
    if (exists) {
      const DcalcAPIndex dcalc_ap_index = scene->dcalcAnalysisPtIndex(min_max);
      auto annotation = graph_->pinPeriodAnnotation(pin, dcalc_ap_index);
      if (annotation)
        return *annotation;
      else
        return min_period;
    }
  }
  return std::nullopt;
}


FindDelays::FindDelays(SearchPred *search_pred,
                       SearchPred *search_non_latch_pred,
                       BfsFwdIterator *iter,
                       StaState *sta) :
  VertexVisitor(),
  StaState(sta),
  search_pred_(search_pred),
  search_non_latch_pred_(search_non_latch_pred),
  iter_(iter)
{
  // StaState::arc_delay_calc_ needs separate state for each thread.
  if (sta->arcDelayCalc())
    arc_delay_calc_ = sta->arcDelayCalc()->copy();
}

FindDelays::FindDelays(const FindDelays &find_delays) :
                       VertexVisitor(),
  StaState(&find_delays),
  search_pred_(find_delays.search_pred_),
  search_non_latch_pred_(find_delays.search_non_latch_pred_),
  iter_(find_delays.iter_)
{
  // StaState::arc_delay_calc_ needs separate state for each thread.
  arc_delay_calc_ = find_delays.arc_delay_calc_->copy();
}

FindDelays::~FindDelays()
{
  delete arc_delay_calc_;
}

VertexVisitor *
FindDelays::copy() const
                 {
                 return new FindDelays(*this);
}

void
FindDelays::copyState(const StaState *sta)
{
  delete arc_delay_calc_;
  StaState::copyState(sta);
  if (sta->arcDelayCalc())
    // StaState::arc_delay_calc_ needs separate state for each thread.
    arc_delay_calc_ = sta->arcDelayCalc()->copy();
}

void
FindDelays::finish(VertexVisitor *visitor)
{
  const auto *worker_visitor = static_cast<FindDelays*>(visitor);
  dcalc_edge_count_ += worker_visitor->dcalc_edge_count_;
  dcalc_check_count_ += worker_visitor->dcalc_check_count_;
}

void
FindDelays::resetDcalcCount()
{
  dcalc_edge_count_ = 0;
  dcalc_check_count_ = 0;
}

void
FindDelays::visit(Vertex *vertex)
{
  enqueueLoopEdges(vertex);
  findVertexDelay(vertex);
}

void
FindDelays::seedRootSlew(Vertex *vertex)
{
  if (vertex->isDriver(network_))
    seedDrvrSlew(vertex);
  else
    seedLoadSlew(vertex);
  iter_->enqueueFanout(vertex);
}

void
FindDelays::seedDrvrSlew(Vertex *drvr_vertex)
{
  const Pin *drvr_pin = drvr_vertex->pin();
  debugPrint(debug_, "delay_calc", 2, "seed driver slew {}",
             drvr_vertex->to_string(this));
  for (const Scene *scene : scenes_) {
    const Sdc *sdc = scene->sdc();
    for (const MinMax *min_max : MinMax::range()) {
      for (const RiseFall *rf : RiseFall::range()) {
        InputDrive *drive = nullptr;
        if (network_->isTopLevelPort(drvr_pin)) {
          Port *port = network_->port(drvr_pin);
          drive = sdc->findInputDrive(port);
        }
        if (drive) {
          const InputDriveCell *drive_cell = drive->driveCell(rf, min_max);
          if (drive_cell && drive_cell->cell()) {
            const LibertyCell *drvr_cell = drive_cell->cell();
            const LibertyPort *from_port = drive_cell->fromPort();
            const LibertyPort *to_port = drive_cell->toPort();
            if (from_port == nullptr)
              from_port = driveCellDefaultFromPort(drvr_cell, to_port);
            findInputDriverDelay(drvr_cell, drvr_pin, drvr_vertex, rf,
                                 from_port, &drive_cell->fromSlews(), to_port,
                                 scene, min_max);
          }
          else
            seedNoDrvrCellSlew(drvr_vertex, drvr_pin, rf, drive, scene, min_max);
        }
        else
          seedNoDrvrSlew(drvr_vertex, drvr_pin, rf, scene, min_max);
      }
    }
  }
}

void
FindDelays::seedNoDrvrCellSlew(Vertex *drvr_vertex,
                               const Pin *drvr_pin,
                               const RiseFall *rf,
                               const InputDrive *drive,
                               const Scene *scene,
                               const MinMax *min_max)
{
  DcalcAPIndex ap_index = scene->dcalcAnalysisPtIndex(min_max);
  Slew slew = default_slew;
  if (auto drive_slew = drive->slew(rf, min_max))
    slew = *drive_slew;
  else if (graph_delay_calc_->bidirectDrvrSlewFromLoad(drvr_pin)) {
    // Top level bidirect driver uses load slew unless
    // bidirect instance paths are disabled.
    Vertex *load_vertex = graph_->pinLoadVertex(drvr_pin);
    slew = graph_->slew(load_vertex, rf, ap_index);
  }
  Delay drive_delay = delay_zero;
  const Parasitic *parasitic;
  float load_cap;
  graph_delay_calc_->parasiticLoad(drvr_pin, rf, scene, min_max, nullptr,
                                   arc_delay_calc_, load_cap, parasitic);
  if (auto drive_res = drive->driveResistance(rf, min_max)) {
    drive_delay = load_cap * *drive_res;
    slew = drive_delay;
  }
  annotateVertexSlew(drvr_vertex, rf, scene, min_max, slew);
  const LoadPinIndexMap load_pin_index_map =
    graph_delay_calc_->makeLoadPinIndexMap(drvr_vertex);
  ArcDcalcResult dcalc_result =
    arc_delay_calc_->inputPortDelay(drvr_pin, delayAsFloat(slew), rf, parasitic,
                                   load_pin_index_map, scene, min_max);
  annotateLoadDelays(drvr_vertex, rf, dcalc_result, load_pin_index_map, 
                     drive_delay, false, scene, min_max);
  arc_delay_calc_->finishDrvrPin();
}

void
FindDelays::seedNoDrvrSlew(Vertex *drvr_vertex,
                           const Pin *drvr_pin,
                           const RiseFall *rf,
                           const Scene *scene,
                           const MinMax *min_max)
{
  DcalcAPIndex ap_index = scene->dcalcAnalysisPtIndex(min_max);
  Slew slew = default_slew;
  // Top level bidirect driver uses load slew unless
  // bidirect instance paths are disabled.
  if (graph_delay_calc_->bidirectDrvrSlewFromLoad(drvr_pin)) {
    Vertex *load_vertex = graph_->pinLoadVertex(drvr_pin);
    slew = graph_->slew(load_vertex, rf, ap_index);
  }
  annotateVertexSlew(drvr_vertex, rf, scene, min_max, slew);
  Parasitic *parasitic = arc_delay_calc_->findParasitic(drvr_pin, rf, scene, min_max);
  const LoadPinIndexMap load_pin_index_map =
    graph_delay_calc_->makeLoadPinIndexMap(drvr_vertex);
  ArcDcalcResult dcalc_result =
    arc_delay_calc_->inputPortDelay(drvr_pin, delayAsFloat(slew), rf, parasitic,
                                   load_pin_index_map, scene, min_max);
  annotateLoadDelays(drvr_vertex, rf, dcalc_result, load_pin_index_map, delay_zero,
                     false, scene, min_max);
  arc_delay_calc_->finishDrvrPin();
}

void
FindDelays::seedLoadSlew(Vertex *vertex)
{
  const Pin *pin = vertex->pin();
  debugPrint(debug_, "delay_calc", 2, "seed load slew {}",
             vertex->to_string(this));
  initSlew(vertex);
  for (const Scene *scene : scenes_) {
    const Sdc *sdc = scene->sdc();
    for (const MinMax *min_max : MinMax::range()) {
      for (const RiseFall *rf : RiseFall::range()) {
        ClockSet *clks = sdc->findLeafPinClocks(pin);
        float slew = 0.0;
        if (clks) {
          slew = min_max->initValue();
          for (Clock *clk : *clks) {
            float clk_slew = clk->slew(rf, min_max);
            if (min_max->compare(clk_slew, slew))
              slew = clk_slew;
          }
        }
        annotateVertexSlew(vertex, rf, scene, min_max, slew);
      }
    }
  }
}

// If a driving cell does not specify a -from_pin, the first port
// defined in the cell that has a timing group to the output port
// is used.  Not exactly reasonable, but it's compatible.
LibertyPort *
FindDelays::driveCellDefaultFromPort(const LibertyCell *cell,
                                     const LibertyPort *to_port)
{
  LibertyPort *from_port = nullptr;
  int from_port_index = 0;
  for (TimingArcSet *arc_set : cell->timingArcSetsTo(to_port)) {
    LibertyPort *set_from_port = arc_set->from();
    int set_from_port_index = findPortIndex(cell, set_from_port);
    if (from_port == nullptr
        || set_from_port_index < from_port_index) {
      from_port = set_from_port;
      from_port_index = set_from_port_index;
    }
  }
  return from_port;
}

// Find the index that port is defined in cell.
int
FindDelays::findPortIndex(const LibertyCell *cell,
                          const LibertyPort *port)
{
  int index = 0;
  LibertyCellPortIterator port_iter(cell);
  while (port_iter.hasNext()) {
    LibertyPort *cell_port = port_iter.next();
    if (cell_port == port)
      return index;
    index++;
  }
  report_->critical(1100, "port not found in cell.");
  return 0;
}

void
FindDelays::findInputDriverDelay(const LibertyCell *drvr_cell,
                                 const Pin *drvr_pin,
                                 Vertex *drvr_vertex,
                                 const RiseFall *rf,
                                 const LibertyPort *from_port,
                                 const DriveCellSlews *from_slews,
                                 const LibertyPort *to_port,
                                 const Scene *scene,
                                 const MinMax *min_max)
{
  debugPrint(debug_, "delay_calc", 2, "  driver cell {} {}",
             drvr_cell->name(),
             rf->shortName());
  for (TimingArcSet *arc_set : drvr_cell->timingArcSets(from_port, to_port)) {
    for (TimingArc *arc : arc_set->arcs()) {
      if (arc->toEdge()->asRiseFall() == rf) {
        float from_slew = (*from_slews)[arc->fromEdge()->index()];
        findInputArcDelay(drvr_pin, drvr_vertex, arc, from_slew, scene, min_max);
      }
    }
  }
}

// Driving cell delay is the load dependent delay, which is the gate
// delay minus the intrinsic delay.  Driving cell delays are annotated
// to the wire arcs from the input port pin to the load pins.
void
FindDelays::findInputArcDelay(const Pin *drvr_pin,
                              Vertex *drvr_vertex,
                              const TimingArc *arc,
                              float from_slew,
                              const Scene *scene,
                              const MinMax *min_max)
{
  debugPrint(debug_, "delay_calc", 3, "  {} {} -> {} {} ({})",
             arc->from()->name(),
             arc->fromEdge()->to_string(),
             arc->to()->name(),
             arc->toEdge()->to_string(),
             arc->role()->to_string());
  const RiseFall *drvr_rf = arc->toEdge()->asRiseFall();
  if (drvr_rf) {
    const Parasitic *parasitic;
    float load_cap;
    graph_delay_calc_->parasiticLoad(drvr_pin, drvr_rf, scene, min_max, nullptr,
                                     arc_delay_calc_, load_cap, parasitic);

    const LoadPinIndexMap load_pin_index_map =
      graph_delay_calc_->makeLoadPinIndexMap(drvr_vertex);
    ArcDcalcResult intrinsic_result =
      arc_delay_calc_->gateDelay(drvr_pin, arc, from_slew, 0.0, nullptr,
                                load_pin_index_map, scene, min_max);
    const ArcDelay &intrinsic_delay = intrinsic_result.gateDelay();

    ArcDcalcResult gate_result = arc_delay_calc_->gateDelay(drvr_pin, arc,
                                                           from_slew, load_cap,
                                                           parasitic, 
                                                           load_pin_index_map,
                                                           scene, min_max);
    const ArcDelay &gate_delay = gate_result.gateDelay();
    const Slew &gate_slew = gate_result.drvrSlew();

    const ArcDelay load_delay = delayDiff(gate_delay, intrinsic_delay, this);
    debugPrint(debug_, "delay_calc", 3,
               "    gate delay = {} intrinsic = {} slew = {}",
               delayAsString(gate_delay, this),
               delayAsString(intrinsic_delay, this),
               delayAsString(gate_slew, this));
    annotateVertexSlew(drvr_vertex, drvr_rf, scene, min_max, gate_slew);
    annotateLoadDelays(drvr_vertex, drvr_rf, gate_result, load_pin_index_map, 
                       load_delay, false, scene, min_max);
    arc_delay_calc_->finishDrvrPin();
  }
}

void
FindDelays::findVertexDelay(Vertex *vertex)
{
  const Pin *pin = vertex->pin();
  debugPrint(debug_, "delay_calc", 2, "find delays {} ({})",
             vertex->to_string(this),
             network_->cellName(network_->instance(pin)));
  // A reference-pin edge can make an input port a non-root. Bidirect port
  // drivers can also be enqueued by their load vertices.
  if (vertex->isRoot()
      || (network_->isTopLevelPort(pin)
          && vertex->isDriver(network_)))
    seedRootSlew(vertex);
  else if (network_->isLeaf(pin)
           && vertex->isDriver(network_)) {
    LoadPinIndexMap load_pin_index_map =
      graph_delay_calc_->makeLoadPinIndexMap(vertex);
    DrvrLoadSlews load_slew_prev;
    if (graph_delay_calc_->delays_exist_)
      load_slew_prev = loadSlews(load_pin_index_map);
    findDriverDelays(vertex, load_pin_index_map);
    if (network_->direction(pin)->isInternal())
      enqueueCheckEdges(vertex);
    graph_->visitFanouts(vertex, search_non_latch_pred_,
                         [this, &load_slew_prev, &load_pin_index_map]
                         (Vertex *fanout) {
                           // Enqueue adjacent vertices even if the load slew
                           // did not change when non-incremental to stride
                           // past annotations.
                           if (!graph_delay_calc_->delays_exist_
                               || loadSlewChanged(fanout, load_slew_prev,
                                                  load_pin_index_map)) {
                             iter_->enqueue(fanout);
                           }
                         });
  }
  else if (vertex->isLoad(network_)) {
    // Load vertex.
    // Includes top level bidirect load vertex with wire edge to bidirect driver.
    enqueueCheckEdges(vertex);
    graph_->visitFanouts(vertex, search_non_latch_pred_,
                         [this] (Vertex *fanout) {
                           iter_->enqueue(fanout);
                         });
  }
}

DrvrLoadSlews
FindDelays::loadSlews(const LoadPinIndexMap &load_pin_index_map)
{
  size_t slew_count = graph_->slewCount();
  DrvrLoadSlews load_slews(load_pin_index_map.size());
  for (auto const [pin, index] : load_pin_index_map) {
    Vertex *load_vertex = graph_->pinLoadVertex(pin);
    SlewSeq &slews = load_slews[index];;
    slews.resize(slew_count);
    for (size_t i = 0; i < slew_count; i++)
      slews[i] = graph_->slew(load_vertex, i);
  }
  return load_slews;
}

bool
FindDelays::loadSlewChanged(Vertex *load_vertex,
                            DrvrLoadSlews &load_slews_prev,
                            const LoadPinIndexMap &load_pin_index_map)
{
  if (load_slews_prev.empty())
    return true;
  size_t index;
  bool exists;
  findKeyValue(load_pin_index_map, load_vertex->pin(), index, exists);
  if (exists) {
    SlewSeq &slews_prev = load_slews_prev[index];;
    size_t slew_count = graph_->slewCount();
    for (size_t i = 0; i < slew_count; i++) {
      const Slew slew = graph_->slew(load_vertex, i);
      if (!delayEqual(slew, slews_prev[i], this))
        return true;
    }
    return false;
  }
  else
    // Fanout thru a non-wire edge (output->output timing arc) is not a load.
    return true;
}

void
FindDelays::enqueueCheckEdges(Vertex *vertex)
{
  if (vertex->hasChecks()) {
    VertexInEdgeIterator edge_iter(vertex, graph_);
    LockGuard lock(graph_delay_calc_->invalid_edge_lock_);
    while (edge_iter.hasNext()) {
      Edge *edge = edge_iter.next();
      if (edge->role()->isTimingCheck())
        graph_delay_calc_->invalid_check_edges_.insert(edge);
    }
  }
  if (vertex->isCheckClk()) {
    VertexOutEdgeIterator edge_iter(vertex, graph_);
    LockGuard lock(graph_delay_calc_->invalid_edge_lock_);
    while (edge_iter.hasNext()) {
      Edge *edge = edge_iter.next();
      if (edge->role()->isTimingCheck())
        graph_delay_calc_->invalid_check_edges_.insert(edge);
    }
  }
  if (network_->isLatchData(vertex->pin())) {
    // Latch D->Q arcs have to be re-evaled if level(D) > level(E)
    // because levelization does not traverse D->Q arcs to break loops.
    VertexOutEdgeIterator edge_iter(vertex, graph_);
    LockGuard lock(graph_delay_calc_->invalid_edge_lock_);
    while (edge_iter.hasNext()) {
      Edge *edge = edge_iter.next();
      if (edge->role() == TimingRole::latchDtoQ())
        graph_delay_calc_->invalid_latch_loop_edges_.insert(edge);
    }
  }
}

void
FindDelays::enqueueLoopEdges(Vertex *vertex)
{
  if (!levelize_->loops().empty()) {
    // The edge delay depends on the slew at one end and the load at the other.
    VertexInEdgeIterator in_edge_iter(vertex, graph_);
    while (in_edge_iter.hasNext())
      enqueueLoopEdge(in_edge_iter.next());
    VertexOutEdgeIterator out_edge_iter(vertex, graph_);
    while (out_edge_iter.hasNext())
      enqueueLoopEdge(out_edge_iter.next());
  }
}

void
FindDelays::enqueueLoopEdge(Edge *edge)
{
  if (edge->isDisabledLoop() && !edge->isWire()) {
    LockGuard lock(graph_delay_calc_->invalid_edge_lock_);
    graph_delay_calc_->invalid_latch_loop_edges_.insert(edge);
  }
}

void
FindDelays::findDriverDelays(Vertex *drvr_vertex,
                             LoadPinIndexMap &load_pin_index_map)
{
  MultiDrvrNet *multi_drvr = graph_delay_calc_->findMultiDrvrNet(drvr_vertex);
  RiseFallExists load_slew_set = {false, false};
  if (multi_drvr == nullptr) {
    initLoadSlews(drvr_vertex);
    findDriverDelays1(drvr_vertex, multi_drvr, load_pin_index_map,
                      load_slew_set);
    zeroUnsetLoadSlews(load_pin_index_map, load_slew_set);
  }
  else if (drvr_vertex == multi_drvr->dcalcDrvr()) {
    initLoadSlews(drvr_vertex);
    const LoadPinIndexMap load_pin_index_map1 =
      graph_delay_calc_->makeLoadPinIndexMap(drvr_vertex);
    // load_pin_index_map is built wrt to the dcalc driver, so if it has no
    // fanin the bidir load vertex has no wire edge and is not in the map.
    // Add it for the sake of the other drivers on the net.
    load_pin_index_map[drvr_vertex->pin()] = load_pin_index_map.size();
    for (Vertex *drvr : multi_drvr->drvrs())
      findDriverDelays1(drvr, multi_drvr, load_pin_index_map,
                        load_slew_set);
    zeroUnsetLoadSlews(load_pin_index_map, load_slew_set);
  }
  arc_delay_calc_->finishDrvrPin();
}

void
FindDelays::initLoadSlews(Vertex *drvr_vertex)
{
  VertexOutEdgeIterator edge_iter(drvr_vertex, graph_);
  while (edge_iter.hasNext()) {
    Edge *wire_edge = edge_iter.next();
    if (wire_edge->isWire()) {
      Vertex *load_vertex = wire_edge->to(graph_);
      for (Scene *scene : scenes_) {
        for (const MinMax *min_max : MinMax::range()) {
          Slew slew_init_value(min_max->initValue());
          for (const RiseFall *rf : RiseFall::range())
            annotateVertexSlew(load_vertex, rf, scene, min_max,
                               slew_init_value);
        }
      }
    }
  }
}

void
FindDelays::findDriverDelays1(Vertex *drvr_vertex,
                              MultiDrvrNet *multi_drvr,
                              const LoadPinIndexMap &load_pin_index_map,
                              RiseFallExists &load_slew_set)
{
  initSlew(drvr_vertex);
  initWireDelays(drvr_vertex);
  bool delay_changed = false;
  RiseFallExists drvr_slew_set = {false, false};
  VertexInEdgeIterator edge_iter(drvr_vertex, graph_);
  while (edge_iter.hasNext()) {
    Edge *edge = edge_iter.next();
    if (!isLatchLoopEdge(edge))
      delay_changed |= findDriverEdgeDelays(drvr_vertex, multi_drvr, edge,
                                            load_pin_index_map,
                                            drvr_slew_set, load_slew_set);
  }
  for (const RiseFall *rf : RiseFall::range()) {
    if (!drvr_slew_set[rf->index()])
      zeroDrvrSlew(drvr_vertex, rf);
  }
  if (delay_changed && graph_delay_calc_->observer_)
    graph_delay_calc_->observer_->delayChangedTo(drvr_vertex);
}

// Init slews to zero on root vertices that are not inputs, such as
// floating input pins.
void
FindDelays::initRootSlews(Vertex *vertex)
{
  for (Scene *scene : scenes_) {
    for (const MinMax *min_max : MinMax::range()) {
      for (const RiseFall *rf : RiseFall::range())
        annotateVertexSlew(vertex, rf, scene, min_max, default_slew);
    }
  }
}

void
FindDelays::findLatchLoopEdgeDelays(Edge *edge)
{
  Vertex *drvr_vertex = edge->to(graph_);
  const Pin *drvr_pin = drvr_vertex->pin();
  Instance *drvr_inst = network_->instance(drvr_pin);
  debugPrint(debug_, "delay_calc", 2, "find {} {}",
             edge->isDisabledLoop() ? "loop" : "latch D->Q",
             sdc_network_->pathName(drvr_inst));
  const LoadPinIndexMap load_pin_index_map =
    graph_delay_calc_->makeLoadPinIndexMap(drvr_vertex);
  RiseFallExists drvr_slew_set = {false, false};
  RiseFallExists load_slew_set = {false, false};
  MultiDrvrNet *multi_drvr = graph_delay_calc_->multiDrvrNet(drvr_vertex);
  bool delay_changed = findDriverEdgeDelays(drvr_vertex, multi_drvr, edge,
                                            load_pin_index_map,
                                            drvr_slew_set, load_slew_set);
  if (delay_changed && graph_delay_calc_->observer_)
    graph_delay_calc_->observer_->delayChangedTo(drvr_vertex);
}

bool
FindDelays::findDriverEdgeDelays(Vertex *drvr_vertex,
                                 const MultiDrvrNet *multi_drvr,
                                 Edge *edge,
                                 const LoadPinIndexMap &load_pin_index_map,
                                 // Return value.
                                 RiseFallExists &drvr_slew_set,
                                 RiseFallExists &load_slew_set)
{
  Vertex *from_vertex = edge->from(graph_);
  const TimingArcSet *arc_set = edge->timingArcSet();
  bool delay_changed = false;
  for (Scene *scene : scenes_) {
    const Mode *mode = scene->mode();
    if (search_pred_->searchFrom(from_vertex, mode)
        && search_pred_->searchThru(edge, mode)) {
      for (const MinMax *min_max : MinMax::range()) {
        for (const TimingArc *arc : arc_set->arcs()) {
          if (searchThru(edge, arc, mode)
              // Constants disable edge cond expression.
              && !mode->sim()->isDisabledCond(edge)) {
            delay_changed |= findDriverArcDelays(drvr_vertex, multi_drvr, edge, arc,
                                                 scene, min_max,
                                                 load_pin_index_map);
            size_t drvr_rf_index = arc->toEdge()->asRiseFall()->index();
            drvr_slew_set[drvr_rf_index] = true;
            load_slew_set[drvr_rf_index] = true;
          }
        }
      }
    }
  }
  if (delay_changed && graph_delay_calc_->observer_) {
    graph_delay_calc_->observer_->delayChangedFrom(from_vertex);
    graph_delay_calc_->observer_->delayChangedFrom(drvr_vertex);
  }
  dcalc_edge_count_++;
  return delay_changed;
}

bool
FindDelays::findDriverArcDelays(Vertex *drvr_vertex,
                                const MultiDrvrNet *multi_drvr,
                                Edge *edge,
                                const TimingArc *arc,
                                const Scene *scene,
                                const MinMax *min_max,
                                const LoadPinIndexMap &load_pin_index_map)
{
  bool delay_changed = false;
  const RiseFall *from_rf = arc->fromEdge()->asRiseFall();
  const RiseFall *drvr_rf = arc->toEdge()->asRiseFall();
  if (from_rf && drvr_rf) {
    const Pin *drvr_pin = drvr_vertex->pin();
    const Parasitic *parasitic;
    float load_cap;
    graph_delay_calc_->parasiticLoad(drvr_pin, drvr_rf, scene, min_max, multi_drvr,
                                     arc_delay_calc_, load_cap, parasitic);

    if (multi_drvr
        && multi_drvr->parallelGates(network_)) {
      ArcDcalcArgSeq dcalc_args = makeDcalcArgs(drvr_vertex, multi_drvr,
                                                edge, arc, scene, min_max);
      ArcDcalcResultSeq dcalc_results =
        arc_delay_calc_->gateDelays(dcalc_args, load_pin_index_map, scene, min_max);
      for (size_t drvr_idx = 0; drvr_idx < dcalc_args.size(); drvr_idx++) {
        ArcDcalcArg &dcalc_arg = dcalc_args[drvr_idx];
        ArcDcalcResult &dcalc_result = dcalc_results[drvr_idx];
        if (dcalc_arg.edge() == edge
            || !isLatchLoopEdge(edge))
          delay_changed |= annotateDelaysSlews(dcalc_arg.edge(), dcalc_arg.arc(),
                                               dcalc_result, load_pin_index_map,
                                               scene, min_max);
      }
    }
    else {
      Vertex *from_vertex = edge->from(graph_);
      const Slew in_slew =
        graph_delay_calc_->edgeFromSlew(from_vertex, from_rf, edge, scene,
                                        min_max);
      ArcDcalcResult dcalc_result = arc_delay_calc_->gateDelay(drvr_pin, arc, in_slew,
                                                              load_cap, parasitic,
                                                              load_pin_index_map,
                                                              scene, min_max);
      if (multi_drvr) {
        LockGuard lock(graph_delay_calc_->multi_drvr_lock_);
        delay_changed |= annotateDelaysSlews(edge, arc, dcalc_result,
                                             load_pin_index_map, scene, min_max);
      }
      else
        delay_changed |= annotateDelaysSlews(edge, arc, dcalc_result,
                                             load_pin_index_map, scene, min_max);
    }
    arc_delay_calc_->finishDrvrPin();
  }
  return delay_changed;
}

ArcDcalcArgSeq
FindDelays::makeDcalcArgs(Vertex *drvr_vertex,
                          const MultiDrvrNet *multi_drvr,
                          Edge *edge,
                          const TimingArc *arc,
                          const Scene *scene,
                          const MinMax *min_max)
{
  ArcDcalcArgSeq dcalc_args;
  for (Vertex *drvr_vertex1 : multi_drvr->drvrs()) {
    auto [edge1, arc1] = drvr_vertex1 == drvr_vertex
      ? std::pair{edge, arc}
      : findParallelEdge(drvr_vertex1, arc);
    // Shockingly one fpga vendor connects outputs with no timing arcs together.
    if (edge1) {
      Vertex *from_vertex = edge1->from(graph_);
      const Pin *from_pin = from_vertex->pin();
      const RiseFall *from_rf = arc1->fromEdge()->asRiseFall();
      const RiseFall *drvr_rf = arc1->toEdge()->asRiseFall();
      const Slew in_slew =
        graph_delay_calc_->edgeFromSlew(from_vertex, from_rf, edge1, scene,
                                        min_max);

      const Pin *drvr_pin1 = drvr_vertex1->pin();
      float load_cap;
      const Parasitic *parasitic;
      graph_delay_calc_->parasiticLoad(drvr_pin1, drvr_rf, scene, min_max,
                                       multi_drvr, arc_delay_calc_,
                                       load_cap, parasitic);
      dcalc_args.emplace_back(from_pin, drvr_pin1, edge1, arc1, in_slew,
                              load_cap, parasitic);
    }
  }
  return dcalc_args;
}

std::pair<Edge *, const TimingArc *>
FindDelays::findParallelEdge(Vertex *vertex,
                             const TimingArc *drvr_arc)
{
  LibertyCell *drvr_cell = drvr_arc->from()->libertyCell();
  LibertyCell *vertex_cell = network_->libertyCell(network_->instance(vertex->pin()));
  VertexInEdgeIterator edge_iter(vertex, graph_);
  if (vertex_cell == drvr_cell) {
    // Homogeneous drivers.
    while (edge_iter.hasNext()) {
      Edge *edge = edge_iter.next();
      if (edge->timingArcSet() == drvr_arc->set()
          && !edge->isBidirectInstPath())
        return {edge, drvr_arc};
    }
  }
  else {
    while (edge_iter.hasNext()) {
      Edge *edge = edge_iter.next();
      for (TimingArc *arc1 : edge->timingArcSet()->arcs()) {
        if (arc1->fromEdge() == drvr_arc->fromEdge()
            && arc1->toEdge() == drvr_arc->toEdge()
            && !edge->isBidirectInstPath())
          return {edge, arc1};
      }
    }
  }
  return {nullptr, nullptr};
}

bool
FindDelays::annotatedSlew(const Vertex *vertex,
                          const RiseFall *rf,
                          const Scene *scene,
                          const MinMax *min_max,
                          Slew &slew) const
{
  if (vertex->slewAnnotated()) {
    float slew1;
    bool exists;
    scene->sdc()->annotatedSlew(vertex->pin(), rf, min_max, slew1, exists);
    if (exists) {
      slew = slew1;
      return true;
    }
  }
  return false;
}

bool
FindDelays::annotatedArcDelay(const Edge *edge,
                              const TimingArc *arc,
                              const Scene *scene,
                              const MinMax *min_max,
                              ArcDelay &delay) const
{
  if (edge->delayAnnotated()) {
    float delay1;
    bool exists;
    const Pin *from_pin = edge->from(graph_)->pin();
    const Pin *to_pin = edge->to(graph_)->pin();
    scene->sdc()->annotatedDelay(from_pin, to_pin, arc, min_max,
                                 delay1, exists);
    if (exists) {
      delay = delay1;
      return true;
    }
  }
  return false;
}

void
FindDelays::annotateVertexSlew(Vertex *vertex,
                               const RiseFall *rf,
                               const Scene *scene,
                               const MinMax *min_max,
                               const Slew &slew)
{
  Slew annotated;
  DcalcAPIndex ap_index = scene->dcalcAnalysisPtIndex(min_max);
  if (annotatedSlew(vertex, rf, scene, min_max, annotated))
    graph_->setSlew(vertex, rf, ap_index, annotated);
  else
    graph_->setSlew(vertex, rf, ap_index, slew);
}

bool
FindDelays::annotateDelaysSlews(Edge *edge,
                                const TimingArc *arc,
                                ArcDcalcResult &dcalc_result,
                                const LoadPinIndexMap &load_pin_index_map,
                                const Scene *scene,
                                const MinMax *min_max)
{
  bool delay_changed = annotateDelaySlew(edge, arc,
                                         dcalc_result.gateDelay(),
                                         dcalc_result.drvrSlew(), scene, min_max);
  if (!isLatchLoopEdge(edge)) {
    Vertex *drvr_vertex = edge->to(graph_);
    annotateLoadDelays(drvr_vertex, arc->toEdge()->asRiseFall(),
                       dcalc_result,
                       load_pin_index_map, delay_zero, true,
                       scene, min_max);
  }
  return delay_changed;
}

// Annotate the gate delay and merge the slew at the driver pin.
// Annotate the wire delays from the gate output to
// each load pin, and the merge the slews at each load pin. 
bool
FindDelays::annotateDelaySlew(Edge *edge,
                              const TimingArc *arc,
                              const ArcDelay &gate_delay,
                              const Slew &gate_slew,
                              const Scene *scene,
                              const MinMax *min_max)
{
  DcalcAPIndex ap_index = scene->dcalcAnalysisPtIndex(min_max);
  debugPrint(debug_, "delay_calc", 3,
             "  {} {} -> {} {} ({}) scene:{}/{}",
             arc->from()->name(),
             arc->fromEdge()->to_string(),
             arc->to()->name(),
             arc->toEdge()->to_string(),
             arc->role()->to_string(),
             scene->name(),
             min_max->to_string());
  debugPrint(debug_, "delay_calc", 3,
             "    gate delay = {} slew = {}",
             delayAsString(gate_delay, this),
             delayAsString(gate_slew, this));
  bool delay_changed = false;
  Vertex *drvr_vertex = edge->to(graph_);
  const RiseFall *drvr_rf = arc->toEdge()->asRiseFall();
  // Merge slews.
  const Slew drvr_slew = graph_->slew(drvr_vertex, drvr_rf, ap_index);
  Slew annotated_slew;
  if (annotatedSlew(drvr_vertex, drvr_rf, scene, min_max, annotated_slew))
    graph_->setSlew(drvr_vertex, drvr_rf, ap_index, annotated_slew);
  else if (delayGreater(gate_slew, drvr_slew, min_max, this)
           && !isLatchLoopEdge(edge)
           && searchThru(edge, arc, scene->sdc()->mode())
           // Constants disable edge cond expression.
           && !scene->sdc()->mode()->sim()->isDisabledCond(edge))
    graph_->setSlew(drvr_vertex, drvr_rf, ap_index, gate_slew);
  ArcDelay delay = gate_delay;
  ArcDelay annotated_delay;
  bool have_annotated = annotatedArcDelay(edge, arc, scene, min_max,
                                          annotated_delay);
  if (have_annotated)
    delay = annotated_delay;
  if (have_annotated
      || !graph_->arcDelayAnnotated(edge, arc, ap_index)) {
    const ArcDelay prev_gate_delay = graph_->arcDelay(edge, arc, ap_index);
    float gate_delay1 = delayAsFloat(delay);
    float prev_gate_delay1 = delayAsFloat(prev_gate_delay);
    if (prev_gate_delay1 == 0.0
        || (std::abs(gate_delay1 - prev_gate_delay1) / prev_gate_delay1
            > graph_delay_calc_->incremental_delay_tolerance_))
      delay_changed = true;
    graph_->setArcDelay(edge, arc, ap_index, delay);
  }
  return delay_changed;
}

// Annotate wire arc delays and load pin slews.
// extra_delay is additional wire delay to add to delay returned
// by the delay calculator.
void
FindDelays::annotateLoadDelays(Vertex *drvr_vertex,
                               const RiseFall *drvr_rf,
                               ArcDcalcResult &dcalc_result,
                               const LoadPinIndexMap &load_pin_index_map,
                               const ArcDelay &extra_delay,
                               bool merge,
                               const Scene *scene,
                               const MinMax *min_max)
{
  VertexOutEdgeIterator edge_iter(drvr_vertex, graph_);
  while (edge_iter.hasNext()) {
    Edge *wire_edge = edge_iter.next();
    if (wire_edge->isWire()) {
      Vertex *load_vertex = wire_edge->to(graph_);
      Pin *load_pin = load_vertex->pin();
      size_t load_idx = load_pin_index_map.at(load_pin);
      const ArcDelay &wire_delay = dcalc_result.wireDelay(load_idx);
      const Slew &load_slew = dcalc_result.loadSlew(load_idx);
      debugPrint(debug_, "delay_calc", 3,
                 "    {} load delay = {} slew = {}",
                 load_vertex->to_string(this),
                 delayAsString(wire_delay, this),
                 delayAsString(load_slew, this));
      Delay wire_delay_extra = delaySum(extra_delay, wire_delay, this);
      annotateLoadDelaySlew(drvr_vertex, wire_edge, wire_delay_extra,
                            load_vertex, load_slew,
                            merge, drvr_rf, scene, min_max);
    }
  }
}

void
FindDelays::annotateLoadDelaySlew(Vertex *drvr_vertex,
                                  Edge *wire_edge,
                                  const Delay &wire_delay,
                                  Vertex *load_vertex,
                                  const Slew &load_slew,
                                  bool merge,
                                  const RiseFall *drvr_rf,
                                  const Scene *scene,
                                  const MinMax *min_max)
{
  DcalcAPIndex ap_index = scene->dcalcAnalysisPtIndex(min_max);
  ArcDelay annotated_delay;
  TimingArc *arc = wireTimingArc(drvr_rf);
  if (annotatedArcDelay(wire_edge, arc, scene, min_max, annotated_delay)) {
    const ArcDelay prev_delay = graph_->wireArcDelay(wire_edge, drvr_rf,
                                                     ap_index);
    if (!delayEqual(prev_delay, annotated_delay, this)) {
      graph_->setWireArcDelay(wire_edge, drvr_rf, ap_index, annotated_delay);
      if (graph_delay_calc_->observer_)
        graph_delay_calc_->observer_->delayChangedTo(load_vertex);
    }
  }
  else if (!graph_->wireDelayAnnotated(wire_edge, drvr_rf, ap_index)) {
    // Multiple timing arcs with the same output transition
    // annotate the same wire edges so they must be combined
    // rather than set.
    const ArcDelay &delay = graph_->wireArcDelay(wire_edge, drvr_rf, ap_index);
    if (!merge
        || delayGreater(wire_delay, delay, min_max, this)) {
      graph_->setWireArcDelay(wire_edge, drvr_rf, ap_index, wire_delay);
      if (graph_delay_calc_->observer_)
        graph_delay_calc_->observer_->delayChangedTo(load_vertex);
    }
  }
  Slew annotated_slew;
  if (annotatedSlew(load_vertex, drvr_rf, scene, min_max, annotated_slew))
    graph_->setSlew(load_vertex, drvr_rf, ap_index, annotated_slew);
  else if (annotatedSlew(drvr_vertex, drvr_rf, scene, min_max, annotated_slew))
    // Copy the driver slew to the load if it is annotated.
    graph_->setSlew(load_vertex, drvr_rf, ap_index, annotated_slew);
  else {
    const Slew slew = graph_->slew(load_vertex, drvr_rf, ap_index);
    if (!merge
        || delayGreater(load_slew, slew, min_max, this))
      graph_->setSlew(load_vertex, drvr_rf, ap_index, load_slew);
  }
}

void
FindDelays::initSlew(Vertex *vertex)
{
  for (Scene *scene : scenes_) {
    for (const MinMax *min_max : MinMax::range()) {
      for (const RiseFall *rf : RiseFall::range()) {
        Slew slew_init(min_max->initValue());
        annotateVertexSlew(vertex, rf, scene, min_max, slew_init);
      }
    }
  }
}

void
FindDelays::zeroUnsetLoadSlews(const LoadPinIndexMap &load_pin_index_map,
                               RiseFallExists &load_slew_set)
{
  if (!load_slew_set[RiseFall::riseIndex()]
      || !load_slew_set[RiseFall::fallIndex()]) {
    for (auto [load_pin, index] : load_pin_index_map) {
      Vertex *load_vertex = graph_->pinLoadVertex(load_pin);
      for (Scene *scene : scenes_) {
        for (const MinMax *min_max : MinMax::range()) {
          for (const RiseFall *rf : RiseFall::range()) {
            if (!load_slew_set[rf->index()])
              annotateVertexSlew(load_vertex, rf, scene, min_max, delay_zero);
          }
        }
      }
    }
  }
}

void
FindDelays::zeroDrvrSlew(Vertex *drvr_vertex,
                         const RiseFall *rf)
{
  for (Scene *scene : scenes_) {
    for (const MinMax *min_max : MinMax::range()) {
      DcalcAPIndex ap_index = scene->dcalcAnalysisPtIndex(min_max);
      annotateVertexSlew(drvr_vertex, rf, scene, min_max, delay_zero);

      // Zero wire delays.
      VertexOutEdgeIterator edge_iter(drvr_vertex, graph_);
      while (edge_iter.hasNext()) {
        Edge *wire_edge = edge_iter.next();
        if (wire_edge->isWire()) {
          ArcDelay annotated;
          TimingArc *arc = wireTimingArc(rf);
          if (annotatedArcDelay(wire_edge, arc, scene, min_max, annotated))
            graph_->setWireArcDelay(wire_edge, rf, ap_index, annotated);
          else if (!graph_->wireDelayAnnotated(wire_edge, rf, ap_index))
            graph_->setWireArcDelay(wire_edge, rf, ap_index, delay_zero);
        }
      }
    }
  }
}

void
FindDelays::initWireDelays(Vertex *drvr_vertex)
{
  VertexOutEdgeIterator edge_iter(drvr_vertex, graph_);
  while (edge_iter.hasNext()) {
    Edge *wire_edge = edge_iter.next();
    if (wire_edge->isWire()) {
      for (Scene *scene : scenes_) {
        for (const MinMax *min_max : MinMax::range()) {
          DcalcAPIndex ap_index = scene->dcalcAnalysisPtIndex(min_max);

          Delay delay_init_value(min_max->initValue());
          for (const RiseFall *rf : RiseFall::range()) {
            ArcDelay annotated;
            TimingArc *arc = wireTimingArc(rf);
            if (annotatedArcDelay(wire_edge, arc, scene, min_max, annotated))
              graph_->setWireArcDelay(wire_edge, rf, ap_index, annotated);
            else if (!graph_->wireDelayAnnotated(wire_edge, rf, ap_index))
              graph_->setWireArcDelay(wire_edge, rf, ap_index,
                                      delay_init_value);
          }
        }
      }
    }
  }
}

void
FindDelays::findCheckEdgeDelays(Edge *edge)
{
  Vertex *from_vertex = edge->from(graph_);
  Vertex *to_vertex = edge->to(graph_);
  TimingArcSet *arc_set = edge->timingArcSet();
  const Pin *to_pin = to_vertex->pin();
  Instance *inst = network_->instance(to_pin);
  debugPrint(debug_, "delay_calc", 2, "find check {} {} -> {}",
             sdc_network_->pathName(inst),
             network_->portName(from_vertex->pin()),
             network_->portName(to_pin));
  bool delay_changed = false;
  for (TimingArc *arc : arc_set->arcs()) {
    const RiseFall *from_rf = arc->fromEdge()->asRiseFall();
    const RiseFall *to_rf = arc->toEdge()->asRiseFall();
    if (from_rf && to_rf) {
      const LibertyPort *related_out_port = arc_set->relatedOut();
      const Pin *related_out_pin = nullptr;
      if (related_out_port)
        related_out_pin = network_->findPin(inst, related_out_port);

      for (Scene *scene : scenes_) {
        for (const MinMax *min_max : MinMax::range()) {
          DcalcAPIndex ap_index = scene->dcalcAnalysisPtIndex(min_max);
          ArcDelay annotated_delay;
          if (annotatedArcDelay(edge, arc, scene, min_max, annotated_delay)) {
            const ArcDelay prev_delay = graph_->arcDelay(edge, arc, ap_index);
            if (!delayEqual(prev_delay, annotated_delay, this))
              delay_changed = true;
            graph_->setArcDelay(edge, arc, ap_index, annotated_delay);
          }
          else if (!graph_->arcDelayAnnotated(edge, arc, ap_index)) {
            const Slew &from_slew =
              graph_delay_calc_->checkEdgeClkSlew(from_vertex, from_rf,
                                                  scene, min_max);
            const Slew to_slew = graph_->slew(to_vertex, to_rf, ap_index);
            debugPrint(debug_, "delay_calc", 3,
                       "  {} {} -> {} {} ({}) scene:{}/{}",
                       arc_set->from()->name(),
                       arc->fromEdge()->to_string(),
                       arc_set->to()->name(),
                       arc->toEdge()->to_string(),
                       arc_set->role()->to_string(),
                       scene->name(),
                       min_max->to_string());
            debugPrint(debug_, "delay_calc", 3,
                       "    from_slew = {} to_slew = {}",
                       delayAsString(from_slew, this),
                       delayAsString(to_slew, this));
            float related_out_cap = 0.0;
            if (related_out_pin)
              related_out_cap =
                graph_delay_calc_->loadCap(related_out_pin, to_rf, scene,
                                           min_max, arc_delay_calc_);
            ArcDelay check_delay = arc_delay_calc_->checkDelay(to_pin, arc, from_slew,
                                                              to_slew, related_out_cap,
                                                              scene, min_max);
            debugPrint(debug_, "delay_calc", 3,
                       "    check_delay = {}",
                       delayAsString(check_delay, this));
            graph_->setArcDelay(edge, arc, ap_index, check_delay);
            delay_changed = true;
            arc_delay_calc_->finishDrvrPin();
          }
        }
      }
    }
  }

  dcalc_check_count_++;
  if (delay_changed && graph_delay_calc_->observer_)
    graph_delay_calc_->observer_->checkDelayChangedTo(to_vertex);
}

////////////////////////////////////////////////////////////////

void
MultiDrvrNet::netCaps(const RiseFall *drvr_rf,
                      const Scene *scene,
                      const MinMax *min_max,
                      // Return values.
                      float &pin_cap,
                      float &wire_cap,
                      float &fanout,
                      bool &has_net_load) const
{
  int index = scene->dcalcAnalysisPtIndex(min_max) * RiseFall::index_count
    + drvr_rf->index();
  const NetCaps &net_caps = net_caps_[index];
  pin_cap = net_caps.pinCap();
  wire_cap = net_caps.wireCap();
  fanout = net_caps.fanout();
  has_net_load = net_caps.hasNetLoad();
}

void
MultiDrvrNet::findCaps(const StaState *sta)
{
  size_t count = RiseFall::index_count * sta->dcalcAnalysisPtCount();
  net_caps_.resize(count);
  const Pin *drvr_pin = dcalc_drvr_->pin();
  for (Scene *scene : sta->scenes()) {
    const Sdc *sdc = scene->sdc();
    for (const MinMax *min_max : MinMax::range()) {
      DcalcAPIndex ap_index = scene->dcalcAnalysisPtIndex(min_max);
      for (const RiseFall *drvr_rf : RiseFall::range()) {
        size_t drvr_rf_index = drvr_rf->index();
        size_t index = ap_index * RiseFall::index_count + drvr_rf_index;
        NetCaps &net_caps = net_caps_[index];
        float pin_cap, wire_cap, fanout;
        bool has_net_load;
        // Find pin and external pin/wire capacitance.
        sdc->connectedCap(drvr_pin, drvr_rf, scene, min_max,
                          pin_cap, wire_cap, fanout, has_net_load);
        net_caps.init(pin_cap, wire_cap, fanout, has_net_load);
      }
    }
  }
}

void
MultiDrvrNet::setDcalcDrvr(Vertex *drvr)
{
  dcalc_drvr_ = drvr;
}

bool
MultiDrvrNet::parallelGates(const Network *network) const
{
  return network->direction(drvrs_[0]->pin())->isOutput();
}

} // namespace sta
