// Copyright 2026 The Manifold Authors.
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//      http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#include "../src/impl.h"
#include "gtest/gtest.h"

namespace {

using namespace manifold;

TEST(Manifold, PinchedStartPreservesPosition) {
  Manifold::Impl mesh;
  // Two tetrahedra share indexed edge 0->1 but have separate halfedge fans.
  // This is the four-manifold intermediate DedupeEdge is meant to separate,
  // not a public MeshGL constructor (which would already repair the pinch).
  const vec3 positions[] = {{2, 3, 5}, {7, 11, 13}, {3, 4, 8},
                            {4, 7, 6}, {1, 2, 3},   {6, 9, 12}};
  for (int i = 0; i < 6; ++i) {
    mesh.vertPos_.push_back(positions[i]);
  }
  const int triangles[][3] = {{0, 1, 2}, {1, 0, 3}, {0, 2, 3}, {2, 1, 3},
                              {0, 1, 4}, {1, 0, 5}, {0, 4, 5}, {4, 1, 5}};
  for (const auto& tri : triangles) {
    for (int vertex : tri) mesh.halfedge_.push_back(vertex, -1, vertex);
  }
  // Pair within each tetrahedron, leaving the shared geometric edge duplicated.
  for (int component = 0; component < 2; ++component) {
    const int first = component * 12;
    for (int e = first; e < first + 12; ++e) {
      for (int p = first; p < first + 12; ++p) {
        if (mesh.halfedge_.Start(e) == mesh.halfedge_.Start(NextHalfedge(p)) &&
            mesh.halfedge_.Start(NextHalfedge(e)) == mesh.halfedge_.Start(p)) {
          mesh.PairUp(e, p);
        }
      }
      ASSERT_GE(mesh.halfedge_.Pair(e), 0) << "unpaired fixture edge";
    }
  }
  vec3 before[24];
  for (int e = 0; e < 24; ++e) {
    before[e] = mesh.vertPos_[mesh.halfedge_.Start(e)];
  }
  mesh.DedupeEdge(0);
  EXPECT_EQ(mesh.NumVert(), 8u);
  EXPECT_EQ(mesh.halfedge_.size(), 24u);
  EXPECT_EQ(mesh.vertPos_[6], positions[1]);
  EXPECT_EQ(mesh.vertPos_[7], positions[0]);
  for (int e = 0; e < 24; ++e) {
    EXPECT_EQ(mesh.vertPos_[mesh.halfedge_.Start(e)], before[e]);
    const int pair = mesh.halfedge_.Pair(e);
    EXPECT_EQ(mesh.halfedge_.Start(e), mesh.halfedge_.End(pair));
  }
  EXPECT_TRUE(mesh.Is2Manifold());
}

}  // namespace
