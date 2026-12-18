#pragma once
#include"collection.h"
#include"ingredientCatalog.h"
#include"mainMenu.h"
#include"seasonalMenu.h"
#include"client.h"
#include"employee.h"
#include"order.h"
#include "diningRoom.h"
#include"measureUnit.h"
#include<vector>
#include<iostream>
#include<string>
#include<utility>

class FileManager;
class NutritionRequest;
class OrderRecommendation;
class Recommendation;

// Outcome of an operation the interface has to report to the user.
struct ActionResult {
	bool ok = true;
	bool critical = false;
	std::string title;
	std::string message;
	std::string warning;
};

// Outcome of an order status change: what was credited to the client and what has to be logged and printed.
struct StatusChange {
	int creditedPoints = 0;
	std::string clientPhoneNumber;
	std::string receiptText;
	std::string logMessage;
};

enum class SeasonalMenuState {
	Active,
	Scheduled,
	NotConfigured
};

// One ingredient of a new recipe: catalog name and amount per whole recipe.
using RecipeLine = std::pair<std::string, float>;

class RestaurantManager {
private:
	IngredientCatalog catalog;
	MainMenu mainMenu;
	SeasonalMenu seasonalMenu;
	DiningRoom diningRoom;
	Collection<Person*> people;
	std::vector<Order> orders;
public:
	RestaurantManager();
	~RestaurantManager();

	const IngredientCatalog& getCatalog()const;
	const MainMenu& getMainMenu()const;
	const SeasonalMenu& getSeasonalMenu()const;
	const Collection<Person*>& getPeople()const;
	const std::vector<Order>& getOrders()const;
	void setNextIngredientId(int nextId);

	void addIngredient(const Ingredient& ingredient);
	void removeIngredient(const std::string& name);
	const Ingredient* findIngredient(const std::string& name) const;
	void printIngredients() const;

	void addToMainMenu(MenuObject* object);
	void addToSeasonalMenu(MenuObject* object);
	void removeFromMainMenu(const std::string& name);
	void removeFromSeasonalMenu(const std::string& name);
	const MenuObject* findInMainMenu(const std::string& name) const;
	const MenuObject* findInSeasonalMenu(const std::string& name) const;
	void printMainMenu() const;
	void printSeasonalMenu() const;
	bool isSeasonalMenuAvailable() const;
	void setMainMenuUpdateDate(int dd, int mm, int yyyy);
	void setSeasonalMenuPeriod(int ddBegin, int mmBegin, int yyyyBegin, int ddEnd, int mmEnd, int yyyyEnd);
	std::vector<const MenuObject*> getAvailableMenuItems() const;
	std::vector<const MenuObject*> getMainMenuDishes() const;
	std::vector<const MenuObject*> getMainMenuDrinks() const;
	std::vector<const MenuObject*> getSeasonalMenuDishes() const;
	std::vector<const MenuObject*> getSeasonalMenuDrinks() const;
	SeasonalMenuState getSeasonalMenuState() const;
	void addMenuItem(bool seasonal, bool isDish, const std::string& title, const std::string& category, float price, int portions, const std::vector<RecipeLine>& recipeLines, int weightOrVolume, int cookingTime, bool isCold);
	void addIngredient(const std::string& name, MeasureUnit unit, float calories, float proteins, float fats, float carbs);

	void addPerson(Person* person);
	void removePerson(const std::string& phoneNumber);
	Person* findPerson(const std::string& phoneNumber);
	const Person* findPerson(const std::string& phoneNumber) const;
	void printPeople(std::ostream& os) const;
	std::vector<const Employee*> getWaiters() const;
	Client* findClient(const std::string& phoneNumber);
	const Client* findClient(const std::string& phoneNumber) const;
	int getClientPoints(const std::string& phoneNumber) const;
	ActionResult signInCustomer(const FileManager& files, const std::string& phoneNumber, const std::string& password) const;
	ActionResult registerCustomer(const FileManager& files, const std::string& firstName, const std::string& lastName, const std::string& middleName, const std::string& phoneNumber, const std::string& password, const std::string& passwordConfirmation);
	bool verifyManagerCredentials(const FileManager& files, const std::string& username, const std::string& password) const;

	void addOrder(const Order& order);
	void removeOrder(int index);
	Order& findOrder(int index);
	const Order& findOrder(int index) const;
	void addItemToOrder(int orderIndex, const MenuObject& object, int amount);
	void removeItemFromOrder(int orderIndex, const std::string& name);
	float calculateOrderTotal(int orderIndex) const;
	void setOrderStatus(int orderIndex, OrderStatus status);
	OrderStatus getOrderStatus(int orderIndex) const;
	int getOrdersCount() const;
	int calculateRedeemableLimit(const std::string& clientPhoneNumber, float subtotal) const;
	int placeOrder(const std::string& clientPhoneNumber, const Cart& cart, int guestCount, int tableNumber, int pointsToRedeem);
	void cancelPlacedOrder(int orderIndex, const std::string& clientPhoneNumber, int redeemedPoints);
	StatusChange changeOrderStatus(const FileManager& files, int orderIndex, OrderStatus requestedStatus);
	std::string getReceiptText(const FileManager& files, int orderIndex) const;
	std::vector<int> getOrderIndicesForManager() const;
	std::vector<int> getClientOrderIndices(const std::string& clientPhoneNumber) const;

	const DiningRoom& getDiningRoom() const;
	void addTable(int number, int capacity);
	void removeTable(int number);
	const DiningTable* findTable(int number) const;
	const DiningTable* findAvailableTable(int guestCount) const;
	std::vector<const DiningTable*> getSuitableTables(int guestCount) const;
	int getLargestTableCapacity() const;
	int assignAvailableTableToOrder(int orderIndex);
	void assignTableToOrder(int orderIndex, int tableNumber);
	void releaseTableFromOrder(int orderIndex);
	void assignWaiterToOrder(int orderIndex, const std::string& waiterPhoneNumber);
	std::string assignRandomWaiterToOrder(int orderIndex);

	std::vector<std::string> findExistingIngredientNames(const std::vector<std::string>& names) const;
	std::vector<OrderRecommendation> recommendMealCombinations(const NutritionRequest& request) const;
	std::vector<Recommendation> recommendDishes(const NutritionRequest& request) const;
};
