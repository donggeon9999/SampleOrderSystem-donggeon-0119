#include "AppController.h"

AppController::AppController(SampleRepository& sampleRepository, ConsoleView& view)
    : sampleRepository(sampleRepository)
    , view(view)
{
}

void AppController::Run()
{
    while (true)
    {
        view.ShowMainMenu();
        int choice = view.ReadMenuChoice();

        if (choice == 1)
        {
            HandleSampleMenu();
        }
        else if (choice == 0)
        {
            break;
        }
        else
        {
            view.ShowError("잘못된 선택입니다.");
        }
    }
}

void AppController::HandleSampleMenu()
{
    while (true)
    {
        view.ShowSampleMenu();
        int choice = view.ReadSampleMenuChoice();

        if (choice == 1)
        {
            HandleRegisterSample();
        }
        else if (choice == 2)
        {
            HandleListSample();
        }
        else if (choice == 3)
        {
            HandleSearchSample();
        }
        else if (choice == 0)
        {
            return;
        }
        else
        {
            view.ShowError("잘못된 선택입니다.");
        }
    }
}

void AppController::HandleRegisterSample()
{
    std::string name = view.PromptSampleName();
    double avgProductionTimeMin = view.PromptAvgProductionTimeMin();
    double yieldRate = view.PromptYieldRate();

    if (name.empty())
    {
        view.ShowError("시료명은 비어 있을 수 없습니다.");
        return;
    }
    if (avgProductionTimeMin <= 0.0)
    {
        view.ShowError("평균 생산시간은 0보다 커야 합니다.");
        return;
    }
    if (yieldRate <= 0.0 || yieldRate > 1.0)
    {
        view.ShowError("수율은 0보다 크고 1 이하이어야 합니다.");
        return;
    }

    Sample& sample = sampleRepository.Add(name, avgProductionTimeMin, yieldRate);
    view.ShowSampleRegistered(sample);
}

void AppController::HandleListSample()
{
    view.ShowSampleList(sampleRepository.GetAll());
}

void AppController::HandleSearchSample()
{
    std::string keyword = view.PromptSearchKeyword();
    auto results = sampleRepository.FindByNameKeyword(keyword);
    view.ShowSampleSearchResults(results, keyword);
}
