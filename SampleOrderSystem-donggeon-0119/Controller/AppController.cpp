#include "AppController.h"

AppController::AppController(SampleRepository& sampleRepository, OrderRepository& orderRepository, ConsoleView& view)
    : sampleRepository(sampleRepository)
    , orderRepository(orderRepository)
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
        else if (choice == 2)
        {
            HandleOrderMenu();
        }
        else if (choice == 3)
        {
            HandleProductionQueue();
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

    if (!sample->RemoveStock(order->GetQuantity()))
    {
        order->SetStatus(OrderStatus::PRODUCING);
        orderRepository.Save();
        view.ShowOrderProducing(*order, *sample);
        return;
    }

    sampleRepository.Save();
    order->SetStatus(OrderStatus::CONFIRMED);
    orderRepository.Save();

    view.ShowOrderApproved(*order, *sample);
}

void AppController::HandleProductionQueue()
{
    auto queue = orderRepository.GetProductionQueue();
    view.ShowProductionQueue(queue);
}
