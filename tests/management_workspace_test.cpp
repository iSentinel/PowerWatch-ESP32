#include "management_workspace.hpp"
#include "read_session.hpp"
#include <cstdio>
#include <type_traits>
using namespace powerwatch::management;

static_assert(!std::is_copy_constructible_v<ManagementWorkspace>);
static_assert(sizeof(RequestFrame)<=4352);
static_assert(sizeof(ReadResponse)<=5120);
static_assert(sizeof(StatusSnapshot)<=512);
static_assert(sizeof(ReadSession)<=128);

int main() {
    std::printf("Management workspace: PASS (request=%zu response=%zu snapshot=%zu session=%zu workspace=%zu budget=%zu)\n",
        sizeof(RequestFrame),sizeof(ReadResponse),sizeof(StatusSnapshot),
        sizeof(ReadSession),sizeof(ManagementWorkspace),management_workspace_limit);
}
