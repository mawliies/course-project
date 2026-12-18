#include"restaurantManager.h"
#include "AllExceptions.h"
#include "fileManager.h"
#include "nutritionRequest.h"
#include "nutritionAdvisor.h"
#include "orderBuilder.h"
#include "passwordHasher.h"
#include "dish.h"
#include "drink.h"
#include <algorithm>
#include <cmath>
#include <ctime>
#include <numeric>
#include <random>
namespace {
	bool isValidCustomerPhone(const std::string& phoneNumber) {
		if (phoneNumber.size() != 13 || phoneNumber.compare(0, 4, "+375") != 0)
			return false;
		return std::all_of(phoneNumber.begin() + 4, phoneNumber.end(), [](char symbol) { return symbol >= '0' && symbol <= '9'; });
	}
	bool equalIgnoringCase(const std::string& first, const std::string& second) {
		return NutritionRequest().normalizeName(first) == NutritionRequest().normalizeName(second);
	}
	ActionResult failure(bool critical, const std::string& title, const std::string& message) {
		ActionResult result;
		result.ok = false;
		result.critical = critical;
		result.title = title;
		result.message = message;
		return result;
	}
}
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





Client* RestaurantManager::findClient(const std::string& phoneNumber) {
	return dynamic_cast<Client*>(findPerson(phoneNumber));
}
const Client* RestaurantManager::findClient(const std::string& phoneNumber) const {
	return dynamic_cast<const Client*>(findPerson(phoneNumber));
}
int RestaurantManager::getClientPoints(const std::string& phoneNumber) const {
	const Client* client = findClient(phoneNumber);
	return client != nullptr ? std::max(0, client->getBonus()) : 0;
}
ActionResult RestaurantManager::signInCustomer(const FileManager& files, const std::string& phoneNumber, const std::string& password) const {
	if (!isValidCustomerPhone(phoneNumber))
		return failure(false, "Invalid phone number", "Enter a phone number in the format +375XXXXXXXXX.");
	std::map<std::string, CustomerAccount> accounts;
	std::string errorMessage;
	if (!files.readCustomerAccounts(accounts, errorMessage))
		return failure(true, "Account file error", errorMessage);
	const auto record = accounts.find(phoneNumber);
	const bool hasRecord = record != accounts.end() && !record->second.salt.empty() && !record->second.hash.empty();
	if (findClient(phoneNumber) == nullptr || !hasRecord || PasswordHasher::hashPassword(record->second.salt, password) != record->second.hash)
		return failure(false, "Sign-in failed", "The phone number or password is incorrect, or no account is registered for this phone number.");
	return ActionResult();
}
ActionResult RestaurantManager::registerCustomer(const FileManager& files, const std::string& firstName, const std::string& lastName, const std::string& middleName, const std::string& phoneNumber, const std::string& password, const std::string& passwordConfirmation) {
	if (firstName.empty() || lastName.empty())
		return failure(false, "Missing details", "Enter your first and last name.");
	if (!isValidCustomerPhone(phoneNumber))
		return failure(false, "Invalid phone number", "Enter a phone number in the format +375XXXXXXXXX.");
	if (password.size() < 8)
		return failure(false, "Weak password", "Use a password containing at least 8 characters.");
	if (password != passwordConfirmation)
		return failure(false, "Password mismatch", "The passwords do not match.");

	std::map<std::string, CustomerAccount> accounts;
	std::string errorMessage;
	if (!files.readCustomerAccounts(accounts, errorMessage))
		return failure(true, "Account file error", errorMessage);
	if (accounts.count(phoneNumber) != 0)
		return failure(false, "Account already exists", "An account already exists for this phone number. Use the Sign In tab.");

	Person* existingPerson = findPerson(phoneNumber);
	Client* client = dynamic_cast<Client*>(existingPerson);
	bool newClientCreated = false;
	if (existingPerson != nullptr && client == nullptr)
		return failure(false, "Phone number unavailable", "This phone number belongs to an employee record.");
	if (client != nullptr) {
		if (!equalIgnoringCase(client->getFirstName(), firstName) || !equalIgnoringCase(client->getLastName(), lastName))
			return failure(false, "Customer record mismatch", "The name does not match the existing customer record for this phone number.");
	}
	else {
		try {
			client = new Client(firstName, lastName, middleName, phoneNumber, 0);
			addPerson(client);
			newClientCreated = true;
		}
		catch (const std::exception& error) {
			delete client;
			return failure(true, "Account creation failed", error.what());
		}
	}

	const std::string salt = PasswordHasher::generateSalt();
	accounts[phoneNumber] = { salt, PasswordHasher::hashPassword(salt, password) };
	if (!files.writeCustomerAccounts(accounts, errorMessage)) {
		if (newClientCreated) {
			try { removePerson(phoneNumber); }
			catch (...) {}
		}
		return failure(true, "Account creation failed", errorMessage);
	}
	try {
		files.saveDatabase(*this);
	}
	catch (const std::exception& error) {
		accounts.erase(phoneNumber);
		files.writeCustomerAccounts(accounts, errorMessage);
		if (newClientCreated) {
			try { removePerson(phoneNumber); files.saveDatabase(*this); }
			catch (...) {}
		}
		return failure(true, "Account creation failed", error.what());
	}

	ActionResult result;
	try {
		files.writeLog("Customer account created for " + phoneNumber);
	}
	catch (const std::exception& error) {
		result.warning = error.what();
	}
	return result;
}
bool RestaurantManager::verifyManagerCredentials(const FileManager& files, const std::string& username, const std::string& password) const {
	ManagerCredentials credentials;
	if (!files.readManagerCredentials(credentials))
		return false;
	return username == credentials.username && PasswordHasher::hashPassword(credentials.salt, password) == credentials.hash;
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
std::vector<const MenuObject*> RestaurantManager::getMainMenuDishes() const {
	std::vector<const MenuObject*> result;
	for (const MenuObject* object : mainMenu.getItems())
		if (dynamic_cast<const Drink*>(object) == nullptr)
			result.push_back(object);
	return result;
}
std::vector<const MenuObject*> RestaurantManager::getMainMenuDrinks() const {
	std::vector<const MenuObject*> result;
	for (const MenuObject* object : mainMenu.getItems())
		if (dynamic_cast<const Drink*>(object) != nullptr)
			result.push_back(object);
	return result;
}
std::vector<const MenuObject*> RestaurantManager::getSeasonalMenuDishes() const {
	std::vector<const MenuObject*> result;
	for (const MenuObject* object : seasonalMenu.getItems())
		if (dynamic_cast<const Drink*>(object) == nullptr)
			result.push_back(object);
	return result;
}
std::vector<const MenuObject*> RestaurantManager::getSeasonalMenuDrinks() const {
	std::vector<const MenuObject*> result;
	for (const MenuObject* object : seasonalMenu.getItems())
		if (dynamic_cast<const Drink*>(object) != nullptr)
			result.push_back(object);
	return result;
}
SeasonalMenuState RestaurantManager::getSeasonalMenuState() const {
	if (seasonalMenu.isAvailable())
		return SeasonalMenuState::Active;
	if (seasonalMenu.getDayBegin() > 0 && seasonalMenu.getDayEnd() > 0)
		return SeasonalMenuState::Scheduled;
	return SeasonalMenuState::NotConfigured;
}
void RestaurantManager::addMenuItem(bool seasonal, bool isDish, const std::string& title, const std::string& category, float price, int portions, const std::vector<RecipeLine>& recipeLines, int weightOrVolume, int cookingTime, bool isCold) {
	Recipe recipe(portions);
	for (const RecipeLine& line : recipeLines)
		recipe.addIngredient(line.second, line.first, catalog);

	MenuObject* object = nullptr;
	if (isDish)
		object = new Dish(title, price, category, recipe, cookingTime, weightOrVolume);
	else
		object = new Drink(title, price, category, recipe, weightOrVolume, isCold);

	try {
		if (seasonal)
			addToSeasonalMenu(object);
		else
			addToMainMenu(object);
	}
	catch (...) {
		delete object;
		throw;
	}
}
void RestaurantManager::addIngredient(const std::string& name, MeasureUnit unit, float calories, float proteins, float fats, float carbs) {
	addIngredient(Ingredient(name, NutritionValue(calories, proteins, fats, carbs), unit));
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
int RestaurantManager::calculateRedeemableLimit(const std::string& clientPhoneNumber, float subtotal) const {
	return LoyaltyPolicy::calculateMaxRedeemablePoints(subtotal, getClientPoints(clientPhoneNumber));
}
//
int RestaurantManager::placeOrder(const std::string& clientPhoneNumber, const Cart& cart, int guestCount, int tableNumber, int pointsToRedeem) {
	Client* client = findClient(clientPhoneNumber);
	if (client == nullptr)
		throw NotFoundException("Client: " + clientPhoneNumber);

	if (pointsToRedeem > client->getBonus())
		throw InvalidOperationException("The customer loyalty balance is insufficient for this redemption.");

	int newOrderIndex = -1;
	int redeemedPointsDeducted = 0;
	try {
		Order order(clientPhoneNumber, OrderStatus::Draft, guestCount);
		for (const CartEntry& entry : cart.getEntries())
			if (entry.item != nullptr)
				order.addItem(*entry.item, entry.quantity);

		if (pointsToRedeem > 0) {
			order.applyLoyaltyRedemption(pointsToRedeem, LoyaltyPolicy::calculateDiscount(pointsToRedeem));
			client->setBonus(client->getBonus() - pointsToRedeem);
			redeemedPointsDeducted = pointsToRedeem;
		}

		addOrder(order);
		newOrderIndex = getOrdersCount() - 1;
		assignTableToOrder(newOrderIndex, tableNumber);
		assignRandomWaiterToOrder(newOrderIndex);
		setOrderStatus(newOrderIndex, OrderStatus::New);
	}
	catch (...) {
		cancelPlacedOrder(newOrderIndex, clientPhoneNumber, redeemedPointsDeducted);
		throw;
	}
	return newOrderIndex;
}
//
void RestaurantManager::cancelPlacedOrder(int orderIndex, const std::string& clientPhoneNumber, int redeemedPoints) {
	try { removeOrder(orderIndex); }
	catch (...) {}
	if (redeemedPoints > 0)
		if (Client* client = findClient(clientPhoneNumber))
			client->setBonus(client->getBonus() + redeemedPoints);
}
StatusChange RestaurantManager::changeOrderStatus(const FileManager& files, int orderIndex, OrderStatus requestedStatus) {
	const OrderStatus currentStatus = getOrderStatus(orderIndex);
	if (requestedStatus == OrderStatus::Preparing && currentStatus != OrderStatus::New)
		throw InvalidOperationException("Only a new order can enter preparation.");
	if (requestedStatus == OrderStatus::Ready && currentStatus != OrderStatus::Preparing)
		throw InvalidOperationException("Only an order in preparation can be marked ready.");
	if (requestedStatus == OrderStatus::Served && currentStatus != OrderStatus::Ready)
		throw InvalidOperationException("Only a ready order can be marked as served.");
	if (requestedStatus == OrderStatus::Cancelled
		&& currentStatus != OrderStatus::New
		&& currentStatus != OrderStatus::Preparing
		&& currentStatus != OrderStatus::Ready)
		throw InvalidOperationException("Only active orders can be cancelled.");

	StatusChange change;
	float amountPaid = 0.0f;
	bool rewardEligible = false;
	if (requestedStatus == OrderStatus::Served) {
		const Order& order = findOrder(orderIndex);
		change.clientPhoneNumber = order.getClientPhoneNumber();
		amountPaid = order.calculatePayableTotal();
		rewardEligible = findClient(change.clientPhoneNumber) != nullptr;
		change.receiptText = files.buildReceipt(*this, orderIndex, std::time(nullptr));
	}

	setOrderStatus(orderIndex, requestedStatus);
	if (requestedStatus == OrderStatus::Served && rewardEligible) {
		if (Client* client = findClient(change.clientPhoneNumber)) {
			change.creditedPoints = LoyaltyPolicy::calculateEarnedPoints(amountPaid);
			if (change.creditedPoints > 0)
				client->setBonus(client->getBonus() + change.creditedPoints);
		}
	}
	change.logMessage = "Updated status of order #" + std::to_string(orderIndex + 1) + " to " + orderStatusName(requestedStatus);
	if (change.creditedPoints > 0)
		change.logMessage += "; credited " + std::to_string(change.creditedPoints) + " loyalty points to " + change.clientPhoneNumber;
	return change;
}
std::string RestaurantManager::getReceiptText(const FileManager& files, int orderIndex) const {
	std::string text;
	if (files.loadReceipt(orderIndex, text))
		return text;
	return files.buildReceipt(*this, orderIndex, 0);
}
std::vector<int> RestaurantManager::getOrderIndicesForManager() const {
	auto statusRank = [](OrderStatus status) {
		switch (status) {
		case OrderStatus::New: return 0;
		case OrderStatus::Ready: return 1;
		case OrderStatus::Preparing: return 2;
		case OrderStatus::Served: return 3;
		case OrderStatus::Cancelled: return 4;
		default: return 5;
		}
		};
	std::vector<int> indices(orders.size());
	std::iota(indices.begin(), indices.end(), 0);
	std::stable_sort(indices.begin(), indices.end(), [&](int left, int right) {
		return statusRank(orders[static_cast<std::size_t>(left)].getStatus()) < statusRank(orders[static_cast<std::size_t>(right)].getStatus());
		});
	return indices;
}
std::vector<int> RestaurantManager::getClientOrderIndices(const std::string& clientPhoneNumber) const {
	std::vector<int> indices;
	for (int index = 0; index < static_cast<int>(orders.size()); ++index)
		if (orders[static_cast<std::size_t>(index)].getClientPhoneNumber() == clientPhoneNumber)
			indices.push_back(index);
	return indices;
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
std::vector<const DiningTable*> RestaurantManager::getSuitableTables(int guestCount) const {
	std::vector<const DiningTable*> available = diningRoom.getAvailableTables(guestCount);
	std::sort(available.begin(), available.end(), [](const DiningTable* left, const DiningTable* right) {
		if (left->getCapacity() != right->getCapacity())
			return left->getCapacity() < right->getCapacity();
		return left->getNumber() < right->getNumber();
		});
	return available;
}
int RestaurantManager::getLargestTableCapacity() const {
	int largest = 1;
	for (const auto& pair : diningRoom.getTables())
		largest = std::max(largest, pair.second.getCapacity());
	return largest;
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





std::vector<std::string> RestaurantManager::findExistingIngredientNames(const std::vector<std::string>& names) const {
	std::vector<std::string> result;
	for (const Ingredient& ingredient : catalog.getAll())
		for (const std::string& name : names)
			if (equalIgnoringCase(ingredient.getName(), name)) {
				result.push_back(ingredient.getName());
				break;
			}
	return result;
}
std::vector<OrderRecommendation> RestaurantManager::recommendMealCombinations(const NutritionRequest& request) const {
	return OrderBuilder().buildRecommendations(*this, request, 2, 3, 8);
}
std::vector<Recommendation> RestaurantManager::recommendDishes(const NutritionRequest& request) const {
	return NutritionAdvisor().recommend(*this, request);
}





RestaurantManager::~RestaurantManager() {
	for (int i = 0; i < people.getSize(); i++)
		delete people.get(i);
}