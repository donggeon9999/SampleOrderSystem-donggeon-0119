#pragma once
#include "../Model/SampleRepository.h"
#include "../Model/OrderRepository.h"
#include "../View/ConsoleView.h"

class AppController
{
public:
    AppController(SampleRepository& sampleRepository, OrderRepository& orderRepository, ConsoleView& view);

    void Run();

private:
    void HandleSampleMenu();
    void HandleRegisterSample();
    void HandleListSample();
    void HandleSearchSample();

    void HandleOrderMenu();
    void HandleCreateOrder();
    void HandleListReservedOrders();
    void HandleApproveOrder();
    void HandleRejectOrder();
    void HandleReleaseOrder();

    void HandleProductionQueue();
    void ProcessProductionQueue();

    void HandleMonitoringMenu();
    void HandleOrderVolumeMonitoring();
    void HandleStockLevelMonitoring();
    void HandleRealtimeDashboard();

    std::vector<StockLevelInfo> BuildStockLevelRows();
    void RenderMonitoringSnapshot();

    SampleRepository& sampleRepository;
    OrderRepository& orderRepository;
    ConsoleView& view;
};
