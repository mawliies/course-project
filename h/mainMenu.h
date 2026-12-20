#pragma once
#include "menu.h"
class MainMenu :public Menu {
private:
	int dd, mm, yyyy;
public:
	MainMenu();
	int getDay()const;
	int getMonth()const;
	int getYear()const;
	void setDate(int dd, int mm, int yyyy);
	bool isAvailable()const override;
	~MainMenu();
};