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

#include "Crpr.hh"

#include <algorithm>
#include <cmath> // abs
#include <set>

#include "ClkInfo.hh"
#include "Debug.hh"
#include "Genclks.hh"
#include "Graph.hh"
#include "Mode.hh"
#include "Network.hh"
#include "Path.hh"
#include "PathEnd.hh"
#include "Sdc.hh"
#include "Search.hh"
#include "Tag.hh"
#include "TagGroup.hh"
#include "TimingRole.hh"
#include "Variables.hh"
#include "VisitPathEnds.hh"

namespace sta {

CheckCrpr::CheckCrpr(StaState *sta) :
  StaState(sta)
{
}

// Find the maximum possible crpr (clock min/max delta delay) for a
// path from it's ClkInfo.
Arrival
CheckCrpr::maxCrpr(const ClkInfo *clk_info)
{
  const Path *crpr_clk_path = clk_info->crprClkPath(this);
  if (crpr_clk_path) {
    Arrival other_arrival = otherMinMaxArrival(crpr_clk_path);
    float crpr_diff = std::abs(delayAsFloat(crpr_clk_path->arrival(),
                                            EarlyLate::late(), this)
                               - delayAsFloat(other_arrival, EarlyLate::early(),
                                              this));
    return crpr_diff;
  }
  return 0.0F;
}

Arrival
CheckCrpr::otherMinMaxArrival(const Path *path)
{
  const MinMax *tgt_min_max = path->tgtClkMinMax(this);
  Tag *tag = path->tag(this);
  VertexPathIterator other_iter(path->vertex(this),
                                path->scene(this), tgt_min_max,
                                path->transition(this),
                                this);
  while (other_iter.hasNext()) {
    Path *other = other_iter.next();
    if (Tag::matchCrpr(other->tag(this), tag))
      return other->arrival();
  }
  // No corresponding path found.
  // Match the arrival so the difference is zero.
  return path->arrival();
}

Crpr
CheckCrpr::checkCrpr(const Path *src_path,
                     const Path *tgt_clk_path)
{
  Crpr crpr;
  Pin *crpr_pin;
  checkCrpr(src_path, tgt_clk_path, crpr, crpr_pin);
  return crpr;
}

void
CheckCrpr::checkCrpr(const Path *src_path,
                     const Path *tgt_clk_path,
                     // Return values.
                     Crpr &crpr,
                     Pin *&crpr_pin)
{
  crpr = 0.0;
  crpr_pin = nullptr;
  if (src_path && tgt_clk_path
      && crprActive(src_path->mode(this))) {
    bool same_pin = (variables_->crprMode() == CrprMode::same_pin);
    checkCrpr1(src_path, tgt_clk_path, same_pin, crpr, crpr_pin);
  }
}

void
CheckCrpr::checkCrpr1(const Path *src_path,
                      const Path *tgt_clk_path,
                      bool same_pin,
                      // Return values.
                      Crpr &crpr,
                      Pin *&crpr_pin)
{
  crpr = 0.0;
  crpr_pin = nullptr;
  const Tag *src_tag = src_path->tag(this);
  const ClkInfo *src_clk_info = src_tag->clkInfo();
  const ClkInfo *tgt_clk_info = tgt_clk_path->tag(this)->clkInfo();
  const Clock *src_clk = src_clk_info->clock();
  const Clock *tgt_clk = tgt_clk_info->clock();
  const Path *src_clk_path = nullptr;
  if (src_tag->isClock())
    src_clk_path = src_path;
  else
    src_clk_path = src_clk_info->crprClkPath(this);
  const MinMax *src_clk_min_max =
    src_clk_path ? src_clk_path->minMax(this) : src_path->minMax(this);
  if (src_clk && tgt_clk
      && crprPossible(src_clk, tgt_clk)
      && src_clk_info->isPropagated()
      && tgt_clk_info->isPropagated()
      // Note that crpr clk min/max is NOT the same as the path min max.
      // For path from latches that are borrowing the enable path
      // is from the opposite min/max of the data.
      && src_clk_min_max != tgt_clk_path->minMax(this)
      && (src_clk_path
          || src_clk->isGenerated())) {
    // Src path from input port clk path can only be from generated clk path.
    if (src_clk_path == nullptr) {
      src_clk_path = portClkPath(src_clk_info->clkEdge(),
                                 src_clk_info->clkSrc(),
                                 src_path->scene(this),
                                 src_path->minMax(this));
    }
    findCrpr(src_clk_path, tgt_clk_path, same_pin, crpr, crpr_pin);
  }
}

// Find the clk path for an input/output port.
Path *
CheckCrpr::portClkPath(const ClockEdge *clk_edge,
                       const Pin *clk_src_pin,
                       const Scene *scene,
                       const MinMax *min_max)
{
  Vertex *clk_vertex = graph_->pinDrvrVertex(clk_src_pin);
  VertexPathIterator path_iter(clk_vertex, scene, min_max,
                               clk_edge->transition(), this);
  while (path_iter.hasNext()) {
    Path *path = path_iter.next();
    if (path->clkEdge(this) == clk_edge
        && path->isClock(this)) {
      return path;
    }
  }
  return nullptr;
}

void
CheckCrpr::findCrpr(const Path *src_clk_path,
                    const Path *tgt_clk_path,
                    bool same_pin,
                    // Return values.
                    Crpr &crpr,
                    Pin *&crpr_pin)
{
  crpr = 0.0;
  crpr_pin = nullptr;
  const Path *src_clk_path1 = src_clk_path;
  const Path *tgt_clk_path1 = tgt_clk_path;
  if (src_clk_path1->clkInfo(this)->clkSrc()
      != tgt_clk_path1->clkInfo(this)->clkSrc()) {
    // Push src/tgt genclk src paths into a vector,
    // The last genclk src path is at index 0.
    ConstPathSeq src_gclk_paths = genClkSrcPaths(src_clk_path1);
    ConstPathSeq tgt_gclk_paths = genClkSrcPaths(tgt_clk_path1);
    // Search from the first gen clk toward the end
    // of the path to find a common root pin.
    int i = src_gclk_paths.size() - 1;
    int j = tgt_gclk_paths.size() - 1;
    for (; i >= 0 && j >= 0; i--, j--) {
      const Path *src_path = src_gclk_paths[i];
      const Path *tgt_path = tgt_gclk_paths[j];
      if (src_path->clkInfo(this)->clkSrc()
          == tgt_path->clkInfo(this)->clkSrc()) {
        src_clk_path1 = src_gclk_paths[i];
        tgt_clk_path1 = tgt_gclk_paths[j];
      }
      else
        break;
    }
  }
  std::map<const Pin*, const Path*> src_pin_map;
  const Path *src = src_clk_path1;
  while (src && !src->isNull()) {
    src_pin_map[src->pin(this)]  = src;
    src = src->prevPath();
  }

  const Path *tgt = tgt_clk_path1;
  src = nullptr;
  Pin *tgt_pin = nullptr;
  while (tgt && !tgt->isNull()) {
    tgt_pin = tgt->pin(this);
    auto src_itr = src_pin_map.find(tgt_pin);
    if (src_itr != src_pin_map.end()) {
      src = src_itr->second;
      break;
    }
    tgt = tgt->prevPath();
  }
  if (src
      && (same_pin
          || src->transition(this) == tgt->transition(this))) {
    debugPrint(debug_, "crpr", 2, "crpr pin {}",
               network_->pathName(tgt_pin));
    if (!variables_->pocvEnabled()
        && (hasReconvergentFanin(src_clk_path1, tgt_pin)
            || hasReconvergentFanin(tgt_clk_path1, tgt_pin)))
      crpr = reconvergentCrpr(src_clk_path1, tgt_clk_path1, same_pin);
    else
      crpr = findCrpr1(src, tgt);
    crpr_pin = tgt_pin;
  }
}

// Override EvalPred::searchTo to search to generated clock pin.
class GenclkSrcFaninPred : public EvalPred
{
public:
  GenclkSrcFaninPred(const StaState *sta);
  bool searchTo(const Vertex *to_vertex,
                const Mode *mode) const override;
  using EvalPred::searchTo;
};

GenclkSrcFaninPred::GenclkSrcFaninPred(const StaState *sta) :
  EvalPred(sta)
{
}

bool
GenclkSrcFaninPred::searchTo(const Vertex *to_vertex,
                             const Mode *mode) const
{
  // NOLINTNEXTLINE(bugprone-parent-virtual-call)
  return SearchPred0::searchTo(to_vertex, mode);
}

// Clock paths that reach a pin thru different fanins share a tag so only the
// path with the worst arrival is kept, but a path with an earlier common pin
// can have the worst slack because it has less crpr.
class ClkFaninVisitor : public PathVisitor
{
public:
  ClkFaninVisitor(const Path *path,
                  SearchPred *pred,
                  const StaState *sta);
  VertexVisitor *copy() const override;
  void visit(Vertex *) override {}
  bool visitFromToPath(const Pin *from_pin,
                       Vertex *from_vertex,
                       const RiseFall *from_rf,
                       Tag *from_tag,
                       Path *from_path,
                       const Arrival &from_arrival,
                       Edge *edge,
                       TimingArc *arc,
                       ArcDelay arc_delay,
                       Vertex *to_vertex,
                       const RiseFall *to_rf,
                       Tag *to_tag,
                       Arrival &to_arrival,
                       const MinMax *min_max) override;
  // Fanin path and delay to path.
  const std::vector<std::pair<const Path*, float>> &fanins() const { return fanins_; }

private:
  const Path *path_;
  std::vector<std::pair<const Path*, float>> fanins_;
};

ClkFaninVisitor::ClkFaninVisitor(const Path *path,
                                 SearchPred *pred,
                                 const StaState *sta) :
  PathVisitor(pred, false, sta),
  path_(path)
{
}

VertexVisitor *
ClkFaninVisitor::copy() const
{
  return new ClkFaninVisitor(path_, pred_, this);
}

bool
ClkFaninVisitor::visitFromToPath(const Pin *,
                                 Vertex *,
                                 const RiseFall *,
                                 Tag *from_tag,
                                 Path *from_path,
                                 const Arrival &from_arrival,
                                 Edge *,
                                 TimingArc *,
                                 ArcDelay,
                                 Vertex *,
                                 const RiseFall *to_rf,
                                 Tag *to_tag,
                                 Arrival &to_arrival,
                                 const MinMax *min_max)
{
  if (from_tag->isClock()
      && min_max == path_->minMax(this)
      // Only one generated clock source path is kept at each pin,
      // so use the fanin paths of the master clock.
      && (path_->clkInfo(this)->isGenClkSrcPath()
          ? (to_tag->scene() == path_->scene(this)
             && to_rf == path_->transition(this)
             && to_tag->clkEdge() == path_->clkEdge(this))
          : Tag::matchCrpr(to_tag, path_->tag(this))))
    fanins_.emplace_back(from_path, delayAsFloat(to_arrival, min_max, this)
                         - delayAsFloat(from_arrival, min_max, this));
  return true;
}

bool
CheckCrpr::hasReconvergentClk(Vertex *vertex)
{
  if (!graph_->hasFaninOne(vertex)) {
    std::set<const Clock*> fanin_clks;
    VertexInEdgeIterator edge_iter(vertex, graph_);
    while (edge_iter.hasNext()) {
      const Edge *edge = edge_iter.next();
      Vertex *from_vertex = edge->from(graph_);
      const TagGroup *tag_group = search_->tagGroup(from_vertex);
      if (!edge->role()->isTimingCheck()
          // Drivers of a multi-driver net do not reconverge.
          && !edge->isWire()
          && tag_group && tag_group->hasClkTag()) {
        std::set<const Clock*> edge_clks;
        VertexPathIterator path_iter(from_vertex, this);
        while (path_iter.hasNext()) {
          const Path *path = path_iter.next();
          if (path->isClock(this) && path->clkInfo(this)->isPropagated())
            edge_clks.insert(path->clock(this));
        }
        for (const Clock *clk : edge_clks) {
          if (!fanin_clks.insert(clk).second)
            return true;
        }
      }
    }
  }
  return false;
}

bool
CheckCrpr::hasReconvergentFanin(const Path *clk_path,
                                const Pin *crpr_pin)
{
  const Path *path = clk_path;
  while (path && !path->isNull() && path->pin(this) != crpr_pin) {
    if (hasReconvergentClk(path->vertex(this)))
      return true;
    path = path->prevPath();
  }
  return false;
}

float
CheckCrpr::reconvergentCrpr(const Path *src_clk_path,
                            const Path *tgt_clk_path,
                            bool same_pin)
{
  CrprSkewMap worst_skews;
  float worst_skew = worstSkew(src_clk_path, tgt_clk_path, same_pin, worst_skews);
  return std::max(clkSkew(src_clk_path, tgt_clk_path) - worst_skew, 0.0F);
}

float
CheckCrpr::worstSkew(const Path *src_clk_path,
                     const Path *tgt_clk_path,
                     bool same_pin,
                     CrprSkewMap &worst_skews)
{
  auto itr = worst_skews.find({src_clk_path, tgt_clk_path});
  if (itr != worst_skews.end())
    return itr->second;
  float skew = clkSkew(src_clk_path, tgt_clk_path);
  float worst_skew = skew;
  if (src_clk_path->pin(this) == tgt_clk_path->pin(this)) {
    if (same_pin
        || src_clk_path->transition(this) == tgt_clk_path->transition(this))
      worst_skew -= delayAsFloat(findCrpr1(src_clk_path, tgt_clk_path));
  }
  else {
    Vertex *src_vertex = src_clk_path->vertex(this);
    Vertex *tgt_vertex = tgt_clk_path->vertex(this);
    bool src_fanin = src_vertex->level() > tgt_vertex->level();
    const Path *clk_path = src_fanin ? src_clk_path : tgt_clk_path;
    Vertex *clk_vertex = src_fanin ? src_vertex : tgt_vertex;
    const MinMax *min_max = clk_path->minMax(this);
    std::vector<std::pair<const Path*, float>> fanins;
    if (hasReconvergentClk(clk_vertex)) {
      GenclkSrcFaninPred genclk_pred(this);
      SearchPred *pred = search_->evalPred();
      if (clk_path->clkInfo(this)->isGenClkSrcPath())
        pred = &genclk_pred;
      ClkFaninVisitor visitor(clk_path, pred, this);
      visitor.visitFaninPaths(clk_vertex, false);
      fanins = visitor.fanins();
    }
    if (fanins.empty()) {
      const Path *prev_path = clk_path->prevPath();
      if (prev_path && !prev_path->isNull())
        fanins.emplace_back(prev_path,
                            delayAsFloat(clk_path->arrival(), min_max, this)
                            - delayAsFloat(prev_path->arrival(), min_max, this));
    }
    bool first = true;
    for (const auto &[fanin, delay] : fanins) {
      float fanin_skew = src_fanin
        ? worstSkew(fanin, tgt_clk_path, same_pin, worst_skews)
        : worstSkew(src_clk_path, fanin, same_pin, worst_skews);
      // Late path delays increase the skew and early path delays reduce it.
      fanin_skew += (min_max == MinMax::max()) ? delay : -delay;
      if (first || fanin_skew > worst_skew)
        worst_skew = fanin_skew;
      first = false;
    }
  }
  worst_skews[{src_clk_path, tgt_clk_path}] = worst_skew;
  return worst_skew;
}

// Positive skew reduces the slack.
float
CheckCrpr::clkSkew(const Path *src_clk_path,
                   const Path *tgt_clk_path)
{
  const MinMax *src_min_max = src_clk_path->minMax(this);
  float skew = delayAsFloat(src_clk_path->arrival(), src_min_max, this)
    - delayAsFloat(tgt_clk_path->arrival(), src_min_max->opposite(), this);
  return src_min_max == MinMax::max() ? skew : -skew;
}

ConstPathSeq
CheckCrpr::genClkSrcPaths(const Path *path)
{
  ConstPathSeq gclk_paths;
  const ClkInfo *clk_info = path->clkInfo(this);
  const ClockEdge *clk_edge = clk_info->clkEdge();
  const Pin *clk_src = clk_info->clkSrc();
  const Mode *mode = path->mode(this);
  const Scene *scene = path->scene(this);
  const MinMax *min_max = path->minMax(this);
  gclk_paths.push_back(path);
  Genclks *genclks = mode->genclks();
  while (clk_edge->clock()->isGenerated()) {
    const Path *genclk_path = genclks->srcPath(clk_edge, clk_src, min_max, scene);
    if (genclk_path == nullptr)
      break;
    clk_info = genclk_path->clkInfo(this);
    clk_src = clk_info->clkSrc();
    clk_edge = clk_info->clkEdge();
    gclk_paths.push_back(genclk_path);
  }
  return gclk_paths;
}

Crpr
CheckCrpr::findCrpr1(const Path *src_clk_path,
                     const Path *tgt_clk_path)
{
  if (variables_->pocvEnabled()) {
    // Remove variation on the common path.
    // Note that the crpr sigma is negative to offset the
    // std_dev of the common clock path.
    const Arrival &src_arrival = src_clk_path->arrival();
    const Arrival &tgt_arrival = tgt_clk_path->arrival();
    float src_clk_time = src_clk_path->clkEdge(this)->time();
    float tgt_clk_time = tgt_clk_path->clkEdge(this)->time();
    float crpr_mean = std::abs(src_arrival.mean() - src_clk_time
                               - (tgt_arrival.mean() - tgt_clk_time));
    // Remove the sigma from both source and target path arrivals.
    float crpr_sigma2 = src_arrival.stdDev2() + tgt_arrival.stdDev2();
    return makeDelay2(crpr_mean, -crpr_sigma2);
  }
  else {
    // The source and target edges are different so the crpr
    // is the min of the source and target max-min delay.
    float src_delta = crprArrivalDiff(src_clk_path);
    float tgt_delta = crprArrivalDiff(tgt_clk_path);
    debugPrint(debug_, "crpr", 2, " src delta {}",
               delayAsString(src_delta, this));
    debugPrint(debug_, "crpr", 2, " tgt delta {}",
               delayAsString(tgt_delta, this));
    float common_delay = std::min(src_delta, tgt_delta);
    debugPrint(debug_, "crpr", 2, " {} delta {}",
               network_->pathName(src_clk_path->pin(this)),
               delayAsString(common_delay, this));
    return common_delay;
  }
}

float
CheckCrpr::crprArrivalDiff(const Path *path)
{
  Arrival other_arrival = otherMinMaxArrival(path);
  const MinMax *min_max = path->minMax(this);
  float crpr_diff = std::abs(delayAsFloat(path->arrival(), min_max, this)
                             - delayAsFloat(other_arrival, min_max->opposite(), this));
  return crpr_diff;
}

Crpr
CheckCrpr::outputDelayCrpr(const Path *src_clk_path,
                           const ClockEdge *tgt_clk_edge)
{
  Crpr crpr;
  Pin *crpr_pin;
  outputDelayCrpr(src_clk_path, tgt_clk_edge, crpr, crpr_pin);
  return crpr;
}

void
CheckCrpr::outputDelayCrpr(const Path *src_path,
                           const ClockEdge *tgt_clk_edge,
                           // Return values.
                           Crpr &crpr,
                           Pin *&crpr_pin)
{
  crpr = 0.0;
  crpr_pin = nullptr;
  const Scene *scene = src_path->scene(this);
  const Mode *mode = scene->mode();
  if (crprActive(mode)) {
    const MinMax *tgt_min_max = src_path->tgtClkMinMax(this);
    bool same_pin = (variables_->crprMode() == CrprMode::same_pin);
    outputDelayCrpr1(src_path, tgt_clk_edge, scene, tgt_min_max,
                     same_pin, crpr, crpr_pin);
  }
}

void
CheckCrpr::outputDelayCrpr1(const Path *src_path,
                            const ClockEdge *tgt_clk_edge,
                            const Scene *scene,
                            const MinMax *min_max,
                            bool same_pin,
                            // Return values.
                            Crpr &crpr,
                            Pin *&crpr_pin)
{
  crpr = 0.0;
  crpr_pin = nullptr;
  const ClkInfo *src_clk_info = src_path->tag(this)->clkInfo();
  const Clock *tgt_clk = tgt_clk_edge->clock();
  const Clock *src_clk = src_path->clock(this);
  if (src_clk && tgt_clk
      && src_clk_info->isPropagated()
      && tgt_clk->isGenerated()
      && tgt_clk->isPropagated()
      && crprPossible(src_clk, tgt_clk)) {
    Path *tgt_genclk_path = portClkPath(tgt_clk_edge,
                                        tgt_clk_edge->clock()->defaultPin(),
                                        scene, min_max);
    const Path *src_clk_path = src_path->clkInfo(this)->crprClkPath(this);
    if (src_clk_path)
      findCrpr(src_clk_path, tgt_genclk_path, same_pin, crpr, crpr_pin);
  }
}

bool
CheckCrpr::crprPossible(const Clock *clk1,
                        const Clock *clk2)
{
  return clk1 && clk2
    && !clk1->isVirtual()
    && !clk2->isVirtual()
    // Generated clocks can have crpr in the source path.
    && (clk1 == clk2
        || clk1->isGenerated()
        || clk2->isGenerated()
        // Different non-generated clocks with the same source pins (using -add).
        || intersects(&clk1->pins(), &clk2->pins(), network_));
}

} // namespace sta
