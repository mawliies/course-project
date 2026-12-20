#include "mainMenu.h"
#include "InvalidDateException.h"
MainMenu::MainMenu() : dd(0), mm(0), yyyy(0) {}
int MainMenu::getDay()const {
	return this->dd;
}
int MainMenu::getMonth()const {
	return this->mm;
}
int MainMenu::getYear()const {
	return this->yyyy;
}
void MainMenu::setDate(int dd, int mm, int yyyy) {
	if (yyyy <= 0 || mm < 1 || mm > 12 || dd < 1)
		throw InvalidDateException("Invalid date");
	if (dd > daysInMonth(mm, yyyy))
		throw InvalidDateException("Day does not exist in this month");

	this->dd = dd;
	this->mm = mm;
	this->yyyy = yyyy;
}
bool MainMenu::isAvailable()const {
	return true;
}
MainMenu::~MainMenu() {}