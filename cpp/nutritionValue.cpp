#include "nutritionValue.h"
#include "InvalidDataException.h"
NutritionValue::NutritionValue(float calories, float protein, float fats, float carbs) {
    if (calories < 0 || protein < 0 || fats < 0 || carbs < 0)
        throw InvalidDataException("Nutrition values cannot be negative");
    this->calories = calories;
    this->protein = protein;
    this->fats = fats;
    this->carbs = carbs;
}
float NutritionValue::getCalories() const {
    return this->calories;
}
float NutritionValue::getProteins() const {
    return this->protein;
}
float NutritionValue::getFats() const {
    return this->fats;
}
float NutritionValue::getCarbs() const {
    return this->carbs;
}
NutritionValue::~NutritionValue() {}
