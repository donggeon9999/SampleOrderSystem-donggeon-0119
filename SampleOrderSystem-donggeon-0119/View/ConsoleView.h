#pragma once
#include <string>
#include <vector>
#include "../Model/Sample.h"
#include "../Model/Order.h"

// 콘솔 입출력만 담당한다. 비즈니스 로직을 포함하지 않는다.
class ConsoleView
{
public:
    // 메인 메뉴
    void ShowMainMenu();
    int ReadMenuChoice();

    // 시료 관리 서브 메뉴
    void ShowSampleMenu();
    int ReadSampleMenuChoice();

    // 시료 등록 입력
    std::string PromptSampleName();
    double PromptAvgProductionTimeMin();
    double PromptYieldRate();

    // 결과 출력
    void ShowSampleRegistered(const Sample& sample);
    void ShowSampleList(const std::vector<Sample>& samples);
    void ShowError(const std::string& message);

    // 시료 검색
    std::string PromptSearchKeyword();
    void ShowSampleSearchResults(const std::vector<const Sample*>& results, const std::string& keyword);

    // 주문 서브 메뉴
    void ShowOrderMenu();
    int ReadOrderMenuChoice();

    // 주문 접수 입력
    std::string PromptSampleIdForOrder();
    std::string PromptCustomerName();
    int PromptOrderQuantity();

    // 주문 결과 출력
    void ShowOrderCreated(const Order& order);
    void ShowOrderList(const std::vector<const Order*>& orders);

    // 주문 승인
    std::string PromptOrderIdToApprove();
    void ShowOrderApproved(const Order& order, const Sample& sample);
    void ShowOrderProducing(const Order& order, const Sample& sample);

    // 생산 라인
    void ShowProductionQueue(const std::vector<const Order*>& queue);

private:
    // 시료 목록/검색 결과가 공유하는 표 출력 헬퍼
    void PrintSampleTableHeader();
    void PrintSampleRow(const Sample& sample);

    // 주문 목록 표 출력 헬퍼
    void PrintOrderTableHeader();
    void PrintOrderRow(const Order& order);
};
