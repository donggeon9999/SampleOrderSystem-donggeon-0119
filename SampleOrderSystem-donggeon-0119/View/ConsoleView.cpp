#include "ConsoleView.h"
#include <algorithm>
#include <iomanip>
#include <iostream>
#include <limits>

void ConsoleView::ShowMainMenu()
{
    std::cout << "\n=====================================\n";
    std::cout << " 반도체 시료 생산주문관리 시스템\n";
    std::cout << "=====================================\n";
    std::cout << "[1] 시료 관리\n";
    std::cout << "[2] 주문\n";
    std::cout << "[3] 생산 라인\n";
    std::cout << "[4] 출고 처리\n";
    std::cout << "[5] 모니터링\n";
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

void ConsoleView::ShowOrderMenu()
{
    std::cout << "\n[주문]\n";
    std::cout << "[1] 주문 접수  [2] 접수된 주문 목록  [3] 주문 승인  [4] 주문 거절  [0] 뒤로\n";
    std::cout << "선택 > ";
}

int ConsoleView::ReadOrderMenuChoice()
{
    return ReadMenuChoice();
}

std::string ConsoleView::PromptSampleIdForOrder()
{
    std::cout << "시료 ID > ";
    std::string sampleId;
    std::getline(std::cin, sampleId);
    return sampleId;
}

std::string ConsoleView::PromptCustomerName()
{
    std::cout << "고객명 > ";
    std::string customerName;
    std::getline(std::cin, customerName);
    return customerName;
}

int ConsoleView::PromptOrderQuantity()
{
    std::cout << "주문 수량 > ";
    int value = -1;
    if (!(std::cin >> value))
    {
        std::cin.clear();
        value = -1;
    }
    std::cin.ignore((std::numeric_limits<std::streamsize>::max)(), '\n');
    return value;
}

void ConsoleView::ShowOrderCreated(const Order& order)
{
    std::cout << "\n주문 접수 완료. 주문ID: " << order.GetOrderId()
        << ", 상태: " << ToString(order.GetStatus()) << "\n";
}

void ConsoleView::ShowOrderList(const std::vector<const Order*>& orders)
{
    std::cout << "\n접수된 주문 목록 (총 " << orders.size() << "건)\n";
    PrintOrderTableHeader();
    for (const auto* order : orders)
    {
        PrintOrderRow(*order);
    }
}

void ConsoleView::PrintOrderTableHeader()
{
    std::cout << std::left
        << std::setw(9) << "주문ID"
        << std::setw(9) << "시료ID"
        << std::setw(16) << "고객명"
        << std::setw(7) << "수량"
        << std::setw(12) << "상태"
        << std::setw(20) << "접수시각" << "\n";
}

void ConsoleView::PrintOrderRow(const Order& order)
{
    std::cout << std::left
        << std::setw(9) << order.GetOrderId()
        << std::setw(9) << order.GetSampleId()
        << std::setw(16) << order.GetCustomerName()
        << std::setw(7) << order.GetQuantity()
        << std::setw(12) << ToString(order.GetStatus())
        << std::setw(20) << order.GetOrderedAt() << "\n";
}

std::string ConsoleView::PromptOrderIdToApprove()
{
    std::cout << "승인할 주문ID > ";
    std::string orderId;
    std::getline(std::cin, orderId);
    return orderId;
}

void ConsoleView::ShowOrderApproved(const Order& order, const Sample& sample)
{
    std::cout << "\n주문 승인 완료. 주문ID: " << order.GetOrderId()
        << ", 상태: " << ToString(order.GetStatus())
        << ", 차감된 재고: " << order.GetQuantity()
        << ", 남은 재고(" << sample.GetId() << "): " << sample.GetStock() << "\n";
}

void ConsoleView::ShowOrderProducing(const Order& order, const Sample& sample)
{
    int shortage = order.GetQuantity() - sample.GetStock();
    std::cout << "\n재고 부족으로 생산 큐에 등록되었습니다. 주문ID: " << order.GetOrderId()
        << ", 상태: " << ToString(order.GetStatus())
        << ", 현재 재고(" << sample.GetId() << "): " << sample.GetStock()
        << ", 부족 수량: " << shortage << "\n";
}

std::string ConsoleView::PromptOrderIdToReject()
{
    std::cout << "거절할 주문ID > ";
    std::string orderId;
    std::getline(std::cin, orderId);
    return orderId;
}

void ConsoleView::ShowOrderRejected(const Order& order)
{
    std::cout << "\n주문 거절 완료. 주문ID: " << order.GetOrderId()
        << ", 상태: " << ToString(order.GetStatus()) << "\n";
}

std::string ConsoleView::PromptOrderIdToRelease()
{
    std::cout << "출고할 주문ID > ";
    std::string orderId;
    std::getline(std::cin, orderId);
    return orderId;
}

void ConsoleView::ShowOrderReleased(const Order& order)
{
    std::cout << "\n출고 완료. 주문ID: " << order.GetOrderId()
        << ", 상태: " << ToString(order.GetStatus()) << "\n";
}

void ConsoleView::ShowProductionQueue(const std::vector<const Order*>& queue)
{
    std::cout << "\n생산 대기 큐 (총 " << queue.size() << "건, FIFO 순)\n";
    if (queue.empty())
    {
        std::cout << "대기 중인 생산 큐가 없습니다.\n";
        return;
    }
    PrintOrderTableHeader();
    for (const auto* order : queue)
    {
        PrintOrderRow(*order);
    }
}

void ConsoleView::ShowProductionStatus(const Order& head, const Sample& sample,
    double elapsedMinutes, double totalMinutes, const std::vector<const Order*>& waitingQueue)
{
    double remaining = (std::max)(0.0, totalMinutes - elapsedMinutes);
    std::cout << "\n[현재 처리 중] 주문ID: " << head.GetOrderId()
        << ", 시료ID: " << sample.GetId()
        << ", 실 생산량: " << head.GetRequiredProductionQuantity()
        << ", 생산 시작 시각: " << head.GetProductionStartedAt()
        << ", 경과 시간: " << elapsedMinutes << "분"
        << ", 필요 시간: " << totalMinutes << "분"
        << ", 남은 시간: " << remaining << "분\n";

    std::cout << "\n[대기 중] (총 " << waitingQueue.size() << "건)\n";
    if (waitingQueue.empty())
    {
        std::cout << "대기 중인 주문이 없습니다.\n";
        return;
    }
    PrintOrderTableHeader();
    for (const auto* order : waitingQueue)
    {
        PrintOrderRow(*order);
    }
}

void ConsoleView::ShowMonitoringMenu()
{
    std::cout << "\n[모니터링]\n";
    std::cout << "[1] 주문량 확인  [2] 재고량 확인  [3] 실시간 대시보드  [0] 뒤로\n";
    std::cout << "선택 > ";
}

int ConsoleView::ReadMonitoringMenuChoice()
{
    return ReadMenuChoice();
}

void ConsoleView::ShowOrderStatusGroup(const std::string& statusLabel, const std::vector<const Order*>& orders)
{
    std::cout << "\n[상태: " << statusLabel << "] (총 " << orders.size() << "건)\n";
    if (orders.empty())
    {
        std::cout << "해당 상태의 주문이 없습니다.\n";
        return;
    }
    PrintOrderTableHeader();
    for (const auto* order : orders)
    {
        PrintOrderRow(*order);
    }
}

void ConsoleView::ShowStockLevelReport(const std::vector<StockLevelInfo>& rows)
{
    std::cout << "\n재고량 확인 (총 " << rows.size() << "종)\n";
    if (rows.empty())
    {
        std::cout << "등록된 시료가 없습니다.\n";
        return;
    }
    PrintStockLevelTableHeader();
    for (const auto& row : rows)
    {
        PrintStockLevelRow(row);
    }
}

void ConsoleView::PrintStockLevelTableHeader()
{
    std::cout << std::left
        << std::setw(8) << "ID"
        << std::setw(22) << "이름"
        << std::setw(8) << "재고"
        << std::setw(10) << "대기수량"
        << std::setw(8) << "상태" << "\n";
}

void ConsoleView::PrintStockLevelRow(const StockLevelInfo& row)
{
    std::cout << std::left
        << std::setw(8) << row.sampleId
        << std::setw(22) << row.sampleName
        << std::setw(8) << row.stock
        << std::setw(10) << row.pendingQuantity
        << std::setw(8) << row.statusLabel << "\n";
}

void ConsoleView::ShowDashboardStarted()
{
    std::cout << "\n실시간 대시보드를 시작합니다. (아무 키나 누르면 종료)\n";
}

void ConsoleView::ShowDashboardRefreshed(const std::string& timestamp)
{
    std::cout << "\n===== 대시보드 갱신 (" << timestamp << ") =====\n";
}

void ConsoleView::ShowDashboardStopped()
{
    std::cout << "\n실시간 대시보드를 종료합니다.\n";
}
