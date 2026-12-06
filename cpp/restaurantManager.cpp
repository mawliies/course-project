#include"restaurantManager.h"
#include "AllExceptions.h"
#include <random>
RestaurantManager::RestaurantManager() {}

const IngredientCatalog& RestaurantManager::getCatalog()const {
	return this->catalog;
}
const MainMenu& RestaurantManager::getMainMenu()const {
	return this->mainMenu;
}
const SeasonalMenu& RestaurantManager::getSeasonalMenu()const {
	return this->seasonalMenu;
}
const Collection<Person*>& RestaurantManager::getPeople()const {
	return this->people;
}
const std::vector<Order>& RestaurantManager::getOrders()const {
	return this->orders;
}
void RestaurantManager::setNextIngredientId(int nextId) {
	catalog.setNextId(nextId);
}





void RestaurantManager::addPerson(Person* person) {
	if (person == nullptr)
		throw InvalidDataException("Cannot add null person");
	if (findPerson(person->getPhoneNumber()) != nullptr)
		throw DuplicateDataException(person->getPhoneNumber());

	people.add(person);
}
Person* RestaurantManager::findPerson(const std::string& phoneNumber) {
	for (int i = 0; i < people.getSize(); i++)
		if (people.get(i)->getPhoneNumber() == phoneNumber)
			return people.get(i);
	return nullptr;
}
const Person* RestaurantManager::findPerson(const std::string& phoneNumber) const {
	for (int i = 0; i < people.getSize(); i++)
		if (people.get(i)->getPhoneNumber() == phoneNumber)
			return people.get(i);
	return nullptr;
}
void RestaurantManager::removePerson(const std::string& phoneNumber) {
	Person* current = findPerson(phoneNumber);

	if (current == nullptr)
		throw NotFoundException(phoneNumber);
	for (const Order& order : orders)
		if (order.getClientPhoneNumber() == phoneNumber)
			throw InvalidOperationException("Cannot remove client who has existing orders");

	for (int i = 0; i < people.getSize(); i++)
		if (people.get(i) == current) {
			people.removeAt(i);
			delete current;
			return;
		}
}
void RestaurantManager::printPeople(std::ostream& os) const {
	for (int i = 0; i < people.getSize(); i++)
		if (people.get(i) != nullptr)
			os << *people.get(i) << "\n";
}





std::vector<const Employee*> RestaurantManager::getWaiters() const {
	std::vector<const Employee*> waiters;
	for (int i = 0; i < people.getSize(); i++) {
		const Employee* employee = dynamic_cast<const Employee*>(people.get(i));
		if (employee != nullptr && employee->getPosition() == StaffPosition::waiter)
			waiters.push_back(employee);
	}
	return waiters;
}
void RestaurantManager::addIngredient(const Ingredient& ingredient) {
	catalog += ingredient;
}
void RestaurantManager::removeIngredient(const std::string& name) {
	const Ingredient* ingredient = catalog.findByName(name);

	if (ingredient == nullptr)
		throw NotFoundException(name);

	int ingredientId = ingredient->getId();

	std::vector<const MenuObject*> mainItems = mainMenu.getItems();
	for (int i = 0; i < mainItems.size(); i++) {
		const std::vector<RecipeIngredient>& recipeIngredients = mainItems[i]->getRecipe().getIngredients();
		for (int j = 0; j < recipeIngredients.size(); j++)
			if (recipeIngredients[j].ingredientId == ingredientId)
				throw InvalidOperationException("Cannot remove ingredient: it is used in menu item " + mainItems[i]->getTitle());
	}
	std::vector<const MenuObject*> seasonalItems = seasonalMenu.getItems();
	for (int i = 0; i < seasonalItems.size(); i++) {
		const std::vector<RecipeIngredient>& recipeIngredients = seasonalItems[i]->getRecipe().getIngredients();
		for (int j = 0; j < recipeIngredients.size(); j++)
			if (recipeIngredients[j].ingredientId == ingredientId)
				throw InvalidOperationException("Cannot remove ingredient: it is used in menu item " + seasonalItems[i]->getTitle());
	}
	catalog.removeIngredient(name);
}
const Ingredient* RestaurantManager::findIngredient(const std::string& name) const {
	return catalog.findByName(name);
}
void RestaurantManager::printIngredients() const {
	catalog.printAll();
}





void RestaurantManager::addToMainMenu(MenuObject* object) {
	if (object != nullptr && seasonalMenu.findInMenu(object->getTitle()) != nullptr)
		throw DuplicateDataException("Object already belongs to seasonal menu: " + object->getTitle());

	mainMenu.addToMenu(object);
}
void RestaurantManager::addToSeasonalMenu(MenuObject* object) {
	if (object != nullptr && mainMenu.findInMenu(object->getTitle()) != nullptr)
		throw DuplicateDataException("Object already belongs to main menu: " + object->getTitle());

	seasonalMenu.addToMenu(object);
}
void RestaurantManager::removeFromMainMenu(const std::string& name) {
	mainMenu.removeFromMenu(name);
}
void RestaurantManager::removeFromSeasonalMenu(const std::string& name) {
	seasonalMenu.removeFromMenu(name);
}
const MenuObject* RestaurantManager::findInMainMenu(const std::string& name) const {
	return mainMenu.findInMenu(name);
}
const MenuObject* RestaurantManager::findInSeasonalMenu(const std::string& name) const {
	return seasonalMenu.findInMenu(name);
}
void RestaurantManager::printMainMenu() const {
	mainMenu.printMenu();
}
void RestaurantManager::printSeasonalMenu() const {
	seasonalMenu.printMenu();
}
bool RestaurantManager::isSeasonalMenuAvailable() const {
	return seasonalMenu.isAvailable();
}
void RestaurantManager::setMainMenuUpdateDate(int dd, int mm, int yyyy) {
	mainMenu.setDate(dd, mm, yyyy);
}
void RestaurantManager::setSeasonalMenuPeriod(int ddBegin, int mmBegin, int yyyyBegin, int ddEnd, int mmEnd, int yyyyEnd) {
	if (!isValidDate(ddBegin, mmBegin, yyyyBegin))
		throw InvalidDateException("Invalid beginning date");
	if (!isValidDate(ddEnd, mmEnd, yyyyEnd))
		throw InvalidDateException("Invalid ending date");

	int beginDate = yyyyBegin * 10000 + mmBegin * 100 + ddBegin;
	int endDate = yyyyEnd * 10000 + mmEnd * 100 + ddEnd;

	if (beginDate > endDate)
		throw InvalidDateRangeException(ddBegin, mmBegin, yyyyBegin, ddEnd, mmEnd, yyyyEnd);
	if (seasonalMenu.getDayBegin() == 0 || seasonalMenu.getDayEnd() == 0) {
		seasonalMenu.setBeginDate(ddBegin, mmBegin, yyyyBegin);
		seasonalMenu.setEndDate(ddEnd, mmEnd, yyyyEnd);
	}
	else {
		int oldEndDate = seasonalMenu.getYearEnd() * 10000 + seasonalMenu.getMonthEnd() * 100 + seasonalMenu.getDayEnd();
		if (beginDate > oldEndDate) {
			seasonalMenu.setEndDate(ddEnd, mmEnd, yyyyEnd);
			seasonalMenu.setBeginDate(ddBegin, mmBegin, yyyyBegin);
		}
		else {
			seasonalMenu.setBeginDate(ddBegin, mmBegin, yyyyBegin);
			seasonalMenu.setEndDate(ddEnd, mmEnd, yyyyEnd);
		}
	}
}
std::vector<const MenuObject*> RestaurantManager::getAvailableMenuItems() const {
	std::vector<const MenuObject*> result = mainMenu.getItems();

	if (seasonalMenu.isAvailable()) {
		std::vector<const MenuObject*> seasonalItems = seasonalMenu.getItems();
		result.insert(result.end(), seasonalItems.begin(), seasonalItems.end());
	}

	return result;
}





void RestaurantManager::addOrder(const Order& order) {
	Person* person = findPerson(order.getClientPhoneNumber());
	if (person == nullptr)
		throw NotFoundException("Client: " + order.getClientPhoneNumber());
	if (dynamic_cast<Client*>(person) == nullptr)
		throw InvalidOperationException("Only clients can have orders");
	if (order.hasAssignedTable())
		throw InvalidOperationException("Add the order first, then assign a table through RestaurantManager");
	orders.push_back(order);
}
void RestaurantManager::removeOrder(int index) {
	if (index < 0 || index >= static_cast<int>(orders.size()))
		throw OutOfRangeException(index, static_cast<int>(orders.size()));
	if (orders[index].hasAssignedTable())
		releaseTableFromOrder(index);
	orders.erase(orders.begin() + index);
}
Order& RestaurantManager::findOrder(int index) {
	if (index < 0 || index >= static_cast<int>(orders.size()))
		throw OutOfRangeException(index, static_cast<int>(orders.size()));

	return orders[index];
}
const Order& RestaurantManager::findOrder(int index) const {
	if (index < 0 || index >= static_cast<int>(orders.size()))
		throw OutOfRangeException(index, static_cast<int>(orders.size()));

	return orders[index];
}
void RestaurantManager::addItemToOrder(int orderIndex, const MenuObject& object, int amount) {
	findOrder(orderIndex).addItem(object, amount);
}
void RestaurantManager::removeItemFromOrder(int orderIndex, const std::string& name) {
	findOrder(orderIndex).removeItem(name);
}
float RestaurantManager::calculateOrderTotal(int orderIndex) const {
	return findOrder(orderIndex).calculateTotal();
}
void RestaurantManager::setOrderStatus(int orderIndex, OrderStatus status) {
	Order& order = findOrder(orderIndex);
	const OrderStatus current = order.getStatus();
	const bool allowed =
		(current == OrderStatus::Draft && status == OrderStatus::New) ||
		(current == OrderStatus::New && (status == OrderStatus::Preparing || status == OrderStatus::Cancelled)) ||
		(current == OrderStatus::Preparing && (status == OrderStatus::Ready || status == OrderStatus::Cancelled)) ||
		(current == OrderStatus::Ready && (status == OrderStatus::Served || status == OrderStatus::Cancelled));
	if (!allowed)
		throw InvalidOperationException("Invalid order status transition. Allowed workflow: New -> Preparing -> Ready -> Served. New, Preparing or Ready orders may be cancelled.");
	if (status == OrderStatus::Served || status == OrderStatus::Cancelled)
		releaseTableFromOrder(orderIndex);
	order.setStatus(status);
}
OrderStatus RestaurantManager::getOrderStatus(int orderIndex) const {
	return findOrder(orderIndex).getStatus();
}
int RestaurantManager::getOrdersCount() const {
	return orders.size();
}





const DiningRoom& RestaurantManager::getDiningRoom() const {
	return diningRoom;
}
void RestaurantManager::addTable(int number, int capacity) {
	diningRoom.addTable(number, capacity);
}
void RestaurantManager::removeTable(int number) {
	diningRoom.removeTable(number);
}
const DiningTable* RestaurantManager::findTable(int number) const {
	return diningRoom.findTable(number);
}
const DiningTable* RestaurantManager::findAvailableTable(int guestCount) const {
	return diningRoom.findAvailableTable(guestCount);
}
void RestaurantManager::assignTableToOrder(int orderIndex, int tableNumber) {
	Order& order = findOrder(orderIndex);
	if (order.hasAssignedTable())
		throw InvalidOperationException("Order already has an assigned table");
	if (order.getStatus() == OrderStatus::Served || order.getStatus() == OrderStatus::Cancelled)
		throw InvalidOperationException("Cannot assign a table to a closed order");
	diningRoom.occupyTable(tableNumber, order.getGuestCount());
	order.setTableNumber(tableNumber);
}
int RestaurantManager::assignAvailableTableToOrder(int orderIndex) {
	Order& order = findOrder(orderIndex);
	if (order.hasAssignedTable())
		throw InvalidOperationException("Order already has an assigned table");
	const DiningTable* table = diningRoom.findAvailableTable(order.getGuestCount());
	if (table == nullptr)
		throw NotFoundException("No available table for this party size");
	const int tableNumber = table->getNumber();
	assignTableToOrder(orderIndex, tableNumber);
	return tableNumber;
}
void RestaurantManager::releaseTableFromOrder(int orderIndex) {
	Order& order = findOrder(orderIndex);
	if (!order.hasAssignedTable())
		return;
	const int tableNumber = order.getTableNumber();
	diningRoom.releaseTable(tableNumber);
	order.setTableNumber(0);
}
void RestaurantManager::assignWaiterToOrder(int orderIndex, const std::string& waiterPhoneNumber) {
	Order& order = findOrder(orderIndex);
	if (order.hasAssignedWaiter())
		throw InvalidOperationException("Order already has an assigned waiter");
	const Employee* waiter = dynamic_cast<const Employee*>(findPerson(waiterPhoneNumber));
	if (waiter == nullptr || waiter->getPosition() != StaffPosition::waiter)
		throw NotFoundException("Waiter: " + waiterPhoneNumber);
	order.setWaiterPhoneNumber(waiterPhoneNumber);
}
std::string RestaurantManager::assignRandomWaiterToOrder(int orderIndex) {
	const std::vector<const Employee*> waiters = getWaiters();
	if (waiters.empty())
		return "";
	static std::mt19937 generator{ std::random_device{}() };
	std::uniform_int_distribution<std::size_t> distribution(0, waiters.size() - 1);
	const std::string phoneNumber = waiters[distribution(generator)]->getPhoneNumber();
	assignWaiterToOrder(orderIndex, phoneNumber);
	return phoneNumber;
}





RestaurantManager::~RestaurantManager() {
	for (int i = 0; i < people.getSize(); i++)
		delete people.get(i);
}