#pragma once
#include<iostream>
class NutritionValue {
private:
	float calories;
	float protein;
	float fats;
	float carbs;
public:
	NutritionValue(float calories, float protein, float fats, float carbs);
	float getCalories()const;
	float getProteins()const;
	float getFats()const;
	float getCarbs()const;
	~NutritionValue();
};
