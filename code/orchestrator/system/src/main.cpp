#include <functional>
#include <thread>
#include <unistd.h>

#include "OrchestratorTCP.h"
#include "TDOA_thread.h"
#include "TUI.h"
#include "event_pair_queue.h"
#include "microphones.h"
#include "plot.h"

int main()
{
    // Objects are destroyed in reverse order, so the TDOA thread (declared last)
    // is stopped and joined first, before the objects it uses are destroyed.
    microphones mics;
    plot p;
    EventPairQueue shared_queue{16};
    OrchestratorTCP orch(5000, shared_queue);
    TUI tui(mics, p);

    p.startPyPlot(mics.snapshot().size(), mics.snapshot());

    sleep(5);

    // The jthread passes its own stop_token to TdoaThread as first argument
    std::jthread TDOA_Thread(TdoaThread, std::ref(shared_queue), std::ref(mics), std::ref(p));

    orch.start();

    // Returns when the user chooses to shut down ATLAS
    tui.run();

    p.stopPyPlot();

    return 0;
}
