#pragma once
#include"collection.h"
#include"ingredientCatalog.h"
#include"mainMenu.h"
#include"seasonalMenu.h"
#include"client.h"
#include"employee.h"
#include"order.h"
#include "diningRoom.h"
#include<vector>
#include<iostream>
#include<string>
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

	void addPerson(Person* person);
	void removePerson(const std::string& phoneNumber);
	Person* findPerson(const std::string& phoneNumber);
	const Person* findPerson(const std::string& phoneNumber) const;
	void printPeople(std::ostream& os) const;
	std::vector<const Employee*> getWaiters() const;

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

	const DiningRoom& getDiningRoom() const;
	void addTable(int number, int capacity);
	void removeTable(int number);
	const DiningTable* findTable(int number) const;
	const DiningTable* findAvailableTable(int guestCount) const;
	int assignAvailableTableToOrder(int orderIndex);
	void assignTableToOrder(int orderIndex, int tableNumber);
	void releaseTableFromOrder(int orderIndex);
	void assignWaiterToOrder(int orderIndex, const std::string& waiterPhoneNumber);
	std::string assignRandomWaiterToOrder(int orderIndex);
};