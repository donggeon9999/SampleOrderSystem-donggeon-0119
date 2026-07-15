#include "ConsoleView.h"
#include <iomanip>
#include <iostream>
#include <limits>

void ConsoleView::ShowMainMenu()
{
    std::cout << "\n=====================================\n";
    std::cout << " 반도체 시료 생산주문관리 시스템\n";
    std::cout << "=====================================\n";
    std::cout << "[1] 시료 관리\n";
    std::cout << "[0] 종료\n";
    std::cout << "선택 > ";
}

int ConsoleView::ReadMenuChoice()
{
    int choice = -1;
    if (!(std::cin >> choice))
    {
        std::cin.clear();
        std::cin.ignore((std::numeric_limits<std::streamsize>::max)(), '\n');
        return -1;
    }
    std::cin.ignore((std::numeric_limits<std::streamsize>::max)(), '\n');
    return choice;
}

void ConsoleView::ShowSampleMenu()
{
    std::cout << "\n[시료 관리]\n";
    std::cout << "[1] 시료 등록  [2] 시료 목록  [3] 시료 검색  [0] 뒤로\n";
    std::cout << "선택 > ";
}

int ConsoleView::ReadSampleMenuChoice()
{
    return ReadMenuChoice();
}

std::string ConsoleView::PromptSampleName()
{
    std::cout << "시료명 > ";
    std::string name;
    std::getline(std::cin, name);
    return name;
}

double ConsoleView::PromptAvgProductionTimeMin()
{
    std::cout << "평균 생산시간(min/ea) > ";
    double value = -1.0;
    if (!(std::cin >> value))
    {
        std::cin.clear();
        value = -1.0;
    }
    std::cin.ignore((std::numeric_limits<std::streamsize>::max)(), '\n');
    return value;
}

double ConsoleView::PromptYieldRate()
{
    std::cout << "수율(0~1) > ";
    double value = -1.0;
    if (!(std::cin >> value))
    {
        std::cin.clear();
        value = -1.0;
    }
    std::cin.ignore((std::numeric_limits<std::streamsize>::max)(), '\n');
    return value;
}

void ConsoleView::ShowSampleRegistered(const Sample& sample)
{
    std::cout << "\n등록 완료. ID: " << sample.GetId() << ", 재고: " << sample.GetStock() << "\n";
}

void ConsoleView::ShowSampleList(const std::vector<Sample>& samples)
{
    std::cout << "\n등록 시료 목록 (총 " << samples.size() << "종)\n";
    PrintSampleTableHeader();
    for (const auto& sample : samples)
    {
        PrintSampleRow(sample);
    }
}

void ConsoleView::ShowError(const std::string& message)
{
    std::cout << "[오류] " << message << "\n";
}

std::string ConsoleView::PromptSearchKeyword()
{
    std::cout << "검색어 > ";
    std::string keyword;
    std::getline(std::cin, keyword);
    return keyword;
}

void ConsoleView::ShowSampleSearchResults(const std::vector<const Sample*>& results, const std::string& keyword)
{
    if (results.empty())
    {
        std::cout << "\n검색 결과가 없습니다. (검색어: " << keyword << ")\n";
        return;
    }

    std::cout << "\n'" << keyword << "' 검색 결과 (총 " << results.size() << "건)\n";
    PrintSampleTableHeader();
    for (const auto* sample : results)
    {
        PrintSampleRow(*sample);
    }
}

void ConsoleView::PrintSampleTableHeader()
{
    std::cout << std::left
        << std::setw(8) << "ID"
        << std::setw(22) << "이름"
        << std::setw(16) << "평균생산시간"
        << std::setw(8) << "수율"
        << std::setw(8) << "재고" << "\n";
}

void ConsoleView::PrintSampleRow(const Sample& sample)
{
    std::cout << std::left
        << std::setw(8) << sample.GetId()
        << std::setw(22) << sample.GetName()
        << std::setw(16) << sample.GetAvgProductionTimeMin()
        << std::setw(8) << sample.GetYieldRate()
        << std::setw(8) << sample.GetStock() << "\n";
}
