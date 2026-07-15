#include "AppController.h"
#include "../Util/TimeUtil.h"
#include "../Util/FileWatcher.h"
#include <algorithm>
#include <cmath>
#include <chrono>
#include <thread>
#include <conio.h>

AppController::AppController(SampleRepository& sampleRepository, OrderRepository& orderRepository, ConsoleView& view)
    : sampleRepository(sampleRepository)
    , orderRepository(orderRepository)
    , view(view)
{
}

void AppController::Run()
{
    ProcessProductionQueue();

    while (true)
    {
        view.ShowMainMenu();
        int choice = view.ReadMenuChoice();

        if (choice == 1)
        {
            HandleSampleMenu();
        }
        else if (choice == 2)
        {
            HandleOrderMenu();
        }
        else if (choice == 3)
        {
            HandleProductionQueue();
        }
        else if (choice == 4)
        {
            HandleReleaseOrder();
        }
        else if (choice == 5)
        {
            HandleMonitoringMenu();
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

void AppController::HandleOrderMenu()
{
    while (true)
    {
        view.ShowOrderMenu();
        int choice = view.ReadOrderMenuChoice();

        if (choice == 1)
        {
            HandleCreateOrder();
        }
        else if (choice == 2)
        {
            HandleListReservedOrders();
        }
        else if (choice == 3)
        {
            HandleApproveOrder();
        }
        else if (choice == 4)
        {
            HandleRejectOrder();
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

void AppController::HandleCreateOrder()
{
    std::string sampleId = view.PromptSampleIdForOrder();
    Sample* sample = sampleRepository.FindById(sampleId);
    if (!sample)
    {
        view.ShowError("존재하지 않는 시료 ID입니다.");
        return;
    }

    std::string customerName = view.PromptCustomerName();
    if (customerName.empty())
    {
        view.ShowError("고객명은 비어 있을 수 없습니다.");
        return;
    }

    int quantity = view.PromptOrderQuantity();
    if (quantity <= 0)
    {
        view.ShowError("주문 수량은 0보다 커야 합니다.");
        return;
    }

    Order& order = orderRepository.Add(sampleId, customerName, quantity);
    view.ShowOrderCreated(order);
}

void AppController::HandleListReservedOrders()
{
    auto reserved = orderRepository.FindByStatus(OrderStatus::RESERVED);
    view.ShowOrderList(reserved);
}

void AppController::HandleApproveOrder()
{
    ProcessProductionQueue();
    HandleListReservedOrders();

    std::string orderId = view.PromptOrderIdToApprove();
    Order* order = orderRepository.FindById(orderId);
    if (!order || order->GetStatus() != OrderStatus::RESERVED)
    {
        view.ShowError("이미 처리되었거나 존재하지 않는 주문입니다.");
        return;
    }

    Sample* sample = sampleRepository.FindById(order->GetSampleId());
    if (!sample)
    {
        view.ShowError("주문에 연결된 시료를 찾을 수 없습니다.");
        return;
    }

    int shortage = order->GetQuantity() - sample->GetStock();
    if (shortage > 0)
    {
        int required = static_cast<int>(std::ceil(shortage / sample->GetYieldRate()));
        order->SetRequiredProductionQuantity(required);
        order->SetStatus(OrderStatus::PRODUCING);
        orderRepository.Save();
        view.ShowOrderProducing(*order, *sample);
        return;
    }

    sample->RemoveStock(order->GetQuantity());
    sampleRepository.Save();
    order->SetStatus(OrderStatus::CONFIRMED);
    orderRepository.Save();

    view.ShowOrderApproved(*order, *sample);
}

void AppController::HandleRejectOrder()
{
    HandleListReservedOrders();

    std::string orderId = view.PromptOrderIdToReject();
    Order* order = orderRepository.FindById(orderId);
    if (!order || order->GetStatus() != OrderStatus::RESERVED)
    {
        view.ShowError("이미 처리되었거나 존재하지 않는 주문입니다.");
        return;
    }

    order->SetStatus(OrderStatus::REJECTED);
    orderRepository.Save();

    view.ShowOrderRejected(*order);
}

void AppController::HandleReleaseOrder()
{
    ProcessProductionQueue();

    auto confirmed = orderRepository.FindByStatus(OrderStatus::CONFIRMED);
    view.ShowOrderList(confirmed);

    std::string orderId = view.PromptOrderIdToRelease();
    Order* order = orderRepository.FindById(orderId);
    if (!order || order->GetStatus() != OrderStatus::CONFIRMED)
    {
        view.ShowError("이미 처리되었거나 존재하지 않는 주문입니다.");
        return;
    }

    order->SetStatus(OrderStatus::RELEASE);
    orderRepository.Save();

    view.ShowOrderReleased(*order);
}

void AppController::HandleProductionQueue()
{
    ProcessProductionQueue();

    auto queue = orderRepository.GetProductionQueue();
    if (queue.empty())
    {
        view.ShowProductionQueue(queue);
        return;
    }

    const Order* head = queue.front();
    Sample* sample = sampleRepository.FindById(head->GetSampleId());
    double totalMinutes = sample->GetAvgProductionTimeMin() * head->GetRequiredProductionQuantity();
    double elapsedMinutes = TimeUtil::MinutesBetween(head->GetProductionStartedAt(), TimeUtil::NowTimestamp());

    std::vector<const Order*> waiting(queue.begin() + 1, queue.end());
    view.ShowProductionStatus(*head, *sample, elapsedMinutes, totalMinutes, waiting);
}

void AppController::ProcessProductionQueue()
{
    while (true)
    {
        auto queue = orderRepository.GetProductionQueue();
        if (queue.empty())
        {
            return;
        }

        Order* head = orderRepository.FindById(queue.front()->GetOrderId());
        Sample* sample = sampleRepository.FindById(head->GetSampleId());
        if (!sample)
        {
            return; // 방어적 처리 (이론상 도달하지 않음)
        }

        if (head->GetRequiredProductionQuantity() < 0)
        {
            int shortage = (std::max)(0, head->GetQuantity() - sample->GetStock());
            int required = shortage == 0 ? 0
                : static_cast<int>(std::ceil(shortage / sample->GetYieldRate()));
            head->SetRequiredProductionQuantity(required);
            orderRepository.Save();
        }

        if (head->GetProductionStartedAt().empty())
        {
            head->SetProductionStartedAt(TimeUtil::NowTimestamp());
            orderRepository.Save();
            return; // 방금 시작했으므로 이번 호출에서는 완료 판정하지 않는다
        }

        double totalMinutes = sample->GetAvgProductionTimeMin() * head->GetRequiredProductionQuantity();
        double elapsedMinutes = TimeUtil::MinutesBetween(head->GetProductionStartedAt(), TimeUtil::NowTimestamp());

        if (elapsedMinutes < totalMinutes)
        {
            return; // 아직 진행 중
        }

        sample->AddStock(head->GetRequiredProductionQuantity());
        sampleRepository.Save();
        head->SetStatus(OrderStatus::CONFIRMED);
        orderRepository.Save();
        // 다음 반복에서 새 head를 다시 조회한다.
    }
}

void AppController::HandleMonitoringMenu()
{
    while (true)
    {
        view.ShowMonitoringMenu();
        int choice = view.ReadMonitoringMenuChoice();

        if (choice == 1)
        {
            HandleOrderVolumeMonitoring();
        }
        else if (choice == 2)
        {
            HandleStockLevelMonitoring();
        }
        else if (choice == 3)
        {
            HandleRealtimeDashboard();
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

void AppController::HandleOrderVolumeMonitoring()
{
    ProcessProductionQueue();

    view.ShowOrderStatusGroup("RESERVED", orderRepository.FindByStatus(OrderStatus::RESERVED));
    view.ShowOrderStatusGroup("PRODUCING", orderRepository.FindByStatus(OrderStatus::PRODUCING));
    view.ShowOrderStatusGroup("CONFIRMED", orderRepository.FindByStatus(OrderStatus::CONFIRMED));
    view.ShowOrderStatusGroup("RELEASE", orderRepository.FindByStatus(OrderStatus::RELEASE));
}

std::vector<StockLevelInfo> AppController::BuildStockLevelRows()
{
    std::vector<StockLevelInfo> rows;
    for (const auto& sample : sampleRepository.GetAll())
    {
        int pending = 0;
        for (const auto& order : orderRepository.GetAll())
        {
            if (order.GetSampleId() != sample.GetId())
            {
                continue;
            }
            OrderStatus status = order.GetStatus();
            if (status == OrderStatus::RESERVED || status == OrderStatus::CONFIRMED ||
                status == OrderStatus::PRODUCING)
            {
                pending += order.GetQuantity();
            }
        }

        std::string statusLabel;
        if (sample.GetStock() >= pending)
        {
            statusLabel = "여유";
        }
        else if (sample.GetStock() > 0)
        {
            statusLabel = "부족";
        }
        else
        {
            statusLabel = "고갈";
        }

        rows.push_back({sample.GetId(), sample.GetName(), sample.GetStock(), pending, statusLabel});
    }
    return rows;
}

void AppController::HandleStockLevelMonitoring()
{
    ProcessProductionQueue();
    view.ShowStockLevelReport(BuildStockLevelRows());
}

void AppController::RenderMonitoringSnapshot()
{
    view.ShowOrderStatusGroup("RESERVED", orderRepository.FindByStatus(OrderStatus::RESERVED));
    view.ShowOrderStatusGroup("PRODUCING", orderRepository.FindByStatus(OrderStatus::PRODUCING));
    view.ShowOrderStatusGroup("CONFIRMED", orderRepository.FindByStatus(OrderStatus::CONFIRMED));
    view.ShowOrderStatusGroup("RELEASE", orderRepository.FindByStatus(OrderStatus::RELEASE));
    view.ShowStockLevelReport(BuildStockLevelRows());
}

void AppController::HandleRealtimeDashboard()
{
    FileWatcher sampleWatcher(sampleRepository.GetFilePath());
    FileWatcher orderWatcher(orderRepository.GetFilePath());
    sampleWatcher.HasChanged(); // 기준선 설정
    orderWatcher.HasChanged();  // 기준선 설정

    view.ShowDashboardStarted();
    ProcessProductionQueue();
    view.ShowDashboardRefreshed(TimeUtil::NowTimestamp());
    RenderMonitoringSnapshot();

    while (true)
    {
        if (_kbhit())
        {
            _getch();
            break;
        }

        bool sampleChanged = sampleWatcher.HasChanged();
        bool orderChanged = orderWatcher.HasChanged();
        if (sampleChanged || orderChanged)
        {
            sampleRepository.Reload();
            orderRepository.Reload();
            ProcessProductionQueue();
            view.ShowDashboardRefreshed(TimeUtil::NowTimestamp());
            RenderMonitoringSnapshot();
        }

        std::this_thread::sleep_for(std::chrono::seconds(1));
    }

    view.ShowDashboardStopped();
}
