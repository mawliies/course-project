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

struct ActionResult {
	bool ok = true;
	bool critical = false;
	std::string title;
	std::string message;
	std::string warning;
};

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

	void addToMainMenu(MenuObject* object);
	void addToSeasonalMenu(MenuObject* object);
	void removeFromMainMenu(const std::string& name);
	void removeFromSeasonalMenu(const std::string& name);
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
	std::vector<const DiningTable*> getSuitableTables(int guestCount) const;
	int getLargestTableCapacity() const;
	void assignTableToOrder(int orderIndex, int tableNumber);
	void releaseTableFromOrder(int orderIndex);
	void assignWaiterToOrder(int orderIndex, const std::string& waiterPhoneNumber);
	std::string assignRandomWaiterToOrder(int orderIndex);

	std::vector<std::string> findExistingIngredientNames(const std::vector<std::string>& names) const;
	std::vector<OrderRecommendation> recommendMealCombinations(const NutritionRequest& request) const;
	std::vector<Recommendation> recommendDishes(const NutritionRequest& request) const;
};
