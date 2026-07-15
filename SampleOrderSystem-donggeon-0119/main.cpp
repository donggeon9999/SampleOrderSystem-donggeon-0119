#include "Model/SampleRepository.h"
#include "Model/OrderRepository.h"
#include "Util/DataPathResolver.h"
#include "View/ConsoleView.h"
#include "Controller/AppController.h"

int main()
{
    std::filesystem::path dataDir = DataPathResolver::ResolveDataDirectory();
    SampleRepository sampleRepository(dataDir / "samples.json");
    OrderRepository orderRepository(dataDir / "orders.json");
    ConsoleView view;
    AppController controller(sampleRepository, orderRepository, view);

    controller.Run();

    return 0;
}
