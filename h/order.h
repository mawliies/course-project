#pragma once
#include <string>
#include"collection.h"
#include"menuObject.h"
#include<vector>

class RestaurantManager;

namespace LoyaltyPolicy {
    inline constexpr int pointsPerBynDiscount = 100;
    inline constexpr int pointsEarnedPerByn = 1;
    float calculateDiscount(int points);
    int calculateEarnedPoints(float amountPaid);
    int calculateMaxRedeemablePoints(float subtotal, int availablePoints);
}

struct OrderItem {
    std::string name;
    int amount;
    float priceAtOrder;
};
enum class OrderStatus {
    Draft,
    New,
    Ready,
    Served,
    Cancelled,
    Preparing // appended to preserve numeric values in existing database files
};
std::string orderStatusName(OrderStatus status);

struct CartEntry {
    const MenuObject* item = nullptr;
    int quantity = 0;
};

class Cart {
private:
    std::vector<CartEntry> entries;
public:
    void add(const MenuObject* item, int quantity);
    void removeAt(int index);
    void clear();
    bool isEmpty() const;
    const std::vector<CartEntry>& getEntries() const;
    float calculateSubtotal() const;
};

class Order {
private:
    std::vector<OrderItem> items;
    std::string clientPhoneNumber;
    OrderStatus status;
    int guestCount;
    int tableNumber;
    float loyaltyDiscount;
    int redeemedBonusPoints;
    std::string waiterPhoneNumber;
    void setTableNumber(int tableNumber);
    void setStatus(OrderStatus status);
    void setWaiterPhoneNumber(const std::string& waiterPhoneNumber);
    friend class RestaurantManager;

public:
    Order(const std::string& clientPhoneNumber, OrderStatus status = OrderStatus::Draft, int guestCount = 1);
    const std::vector<OrderItem>& getItems() const;
    void addItem(const MenuObject& object, int amount);
    void removeItem(std::string name);
    void restore(const OrderItem& item);
    float calculateTotal() const;
    float calculatePayableTotal() const;
    int calculateEarnedPoints() const;
    int getEarnedPoints() const;
    float getLoyaltyDiscount() const;
    int getRedeemedBonusPoints() const;
    void applyLoyaltyRedemption(int points, float discountAmount);
    std::string getClientPhoneNumber() const;
    int getGuestCount() const;
    int getTableNumber() const;
    bool hasAssignedTable() const;
    std::string getWaiterPhoneNumber() const;
    bool hasAssignedWaiter() const;
    OrderStatus getStatus() const;
    ~Order();
};