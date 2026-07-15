#include "Model/SampleRepository.h"
#include "View/ConsoleView.h"
#include "Controller/AppController.h"

int main()
{
    SampleRepository sampleRepository;
    ConsoleView view;
    AppController controller(sampleRepository, view);

    controller.Run();

    return 0;
}
