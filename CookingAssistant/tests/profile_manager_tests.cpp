#include "test_support.h"
#include "profile_manager.h"
#include "Auxiliary.h"
#include "user.h"

TEST_F(TemporaryDataDirectory, SavesProfileToJson) {
    User user;
    user.name = "Test User";
    user.age = 24;
    user.gender = "female";
    user.weight = 58.5;
    user.height = 1.67;
    user.target = "maintenance";
    user.activity_level = "regular_workouts";
    user.calorie_norm = 1900;
    user.allergens = {"peanuts", "milk"};
    user.liked_products = {"tomato"};
    user.disliked_products = {"mushroom"};
    user.disliked_dishes = {"dish-1"};

    ProfileManager::save_user_to_file(user);

    ASSERT_TRUE(std::filesystem::exists(directory / "profile.json"));
    const auto saved = Auxiliary::load_json("profile.json");
    EXPECT_EQ(saved.at("name"), "Test User");
    EXPECT_EQ(saved.at("age"), 24);
    EXPECT_DOUBLE_EQ(saved.at("weight").get<double>(), 58.5);
    EXPECT_EQ(saved.at("allergens").size(), 2u);
    EXPECT_EQ(saved.at("liked_products").at(0), "tomato");
}

TEST_F(TemporaryDataDirectory, ReadsSavedProfile) {
    write_text("profile.json",
        R"({"name":"Lena","age":21,"gender":"female","weight":55.5,"height":1.65,"target":"weight_loss","activity_level":"light_exertion","calorie_norm":1750,"allergens":["nuts"],"liked_products":["apple"],"disliked_products":["fish"],"disliked_dishes":["meal-7"]})");
    User user;

    ProfileManager::read_user_from_file(user);

    EXPECT_EQ(user.name, "Lena");
    EXPECT_EQ(user.age, 21);
    EXPECT_DOUBLE_EQ(user.weight, 55.5);
    EXPECT_EQ(user.target, "weight_loss");
    EXPECT_EQ(user.allergens, (std::vector<std::string>{"nuts"}));
    EXPECT_EQ(user.disliked_dishes, (std::vector<std::string>{"meal-7"}));
}

TEST_F(TemporaryDataDirectory, MissingProfileDoesNotChangeUser) {
    User user;
    user.name = "Existing";
    user.age = 30;

    ProfileManager::read_user_from_file(user);

    EXPECT_EQ(user.name, "Existing");
    EXPECT_EQ(user.age, 30);
}

TEST_F(TemporaryDataDirectory, MissingFieldsUseDefaultValues) {
    write_text("profile.json", R"({"name":"Partial"})");
    User user;
    user.age = 90;

    ProfileManager::read_user_from_file(user);

    EXPECT_EQ(user.name, "Partial");
    EXPECT_EQ(user.age, 0);
    EXPECT_EQ(user.gender, "not_chosen");
    EXPECT_EQ(user.target, "not_chosen");
    EXPECT_TRUE(user.allergens.empty());
}

TEST_F(TemporaryDataDirectory, InvalidJsonDoesNotThrow) {
    write_text("profile.json", "invalid json");
    User user;
    EXPECT_NO_THROW(ProfileManager::read_user_from_file(user));
}

TEST_F(TemporaryDataDirectory, DeletesExistingProfile) {
    write_text("profile.json", "{}");
    EXPECT_TRUE(ProfileManager::delete_profile());
    EXPECT_FALSE(std::filesystem::exists(directory / "profile.json"));
}

TEST_F(TemporaryDataDirectory, DeletingMissingProfileSucceeds) {
    EXPECT_TRUE(ProfileManager::delete_profile());
}
