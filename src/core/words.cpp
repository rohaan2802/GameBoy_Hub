#include "core/words.hpp"

namespace gameboy {

const std::vector<std::string>& fruit_words() {
    static const std::vector<std::string> words = {
        "apple",       "banana",     "grape",       "orange",      "mango",
        "pear",        "peach",      "plum",        "lemon",       "melon",
        "kiwi",        "cherry",     "lime",        "fig",         "date",
        "guava",       "papaya",     "apricot",     "pineapple",   "blueberry",
        "strawberry",  "raspberry",  "blackberry",  "watermelon",  "coconut",
        "pomegranate", "cranberry",  "nectarine",   "tangerine",   "cantaloupe",
        "lychee",      "dragonfruit", "jackfruit",  "passionfruit", "persimmon",
        "starfruit",   "olive",      "mulberry",    "currant",     "quince",
        "loganberry",  "satsuma",    "gooseberry",  "jabuticaba",  "rambutan",
        "durian",      "longan",     "boysenberry", "honeydew",    "acerola",
        "bloodorange",
    };
    return words;
}

const std::vector<std::string>& vegetable_words() {
    static const std::vector<std::string> words = {
        "carrot",      "potato",     "tomato",      "cucumber",     "spinach",
        "onion",       "garlic",     "pepper",      "lettuce",      "broccoli",
        "cauliflower", "cabbage",    "zucchini",    "pumpkin",      "eggplant",
        "radish",      "turnip",     "celery",      "parsley",      "beet",
        "leek",        "kale",       "chard",       "asparagus",    "artichoke",
        "okra",        "peas",       "beans",       "corn",         "sweetpotato",
        "yam",         "mushroom",   "ginger",      "shallot",      "parsnip",
        "fennel",      "basil",      "cilantro",    "dill",         "arugula",
        "watercress",  "mustardgreens", "bokchoy",  "brusselsprouts", "chili",
        "squash",      "scallion",   "mint",        "oregano",      "chive",
    };
    return words;
}

const std::vector<std::string>& general_words() {
    static const std::vector<std::string> words = {
        "house",  "river",  "cloud",  "school", "table",  "chair",  "pencil",
        "paper",  "window", "garden", "book",   "door",   "phone",  "flower",
        "clock",  "bridge", "lamp",   "shirt",  "pants",  "plate",  "glass",
        "knife",  "spoon",  "tree",   "bird",   "dog",    "cat",    "fish",
        "train",  "bus",    "car",    "road",   "sun",    "moon",   "star",
        "beach",  "park",   "lake",   "desk",   "cup",    "bed",    "box",
        "bag",    "hat",    "shoe",   "bell",   "key",    "rug",    "wall",
        "roof",
    };
    return words;
}

const std::vector<std::string>& wordle_words() {
    static const std::vector<std::string> words = {
        "apple", "grape", "peach", "berry", "lemon",
        "mango", "plums", "dates", "pears", "melon",
    };
    return words;
}

}  // namespace gameboy
