#include "allergens.h"

#include <unordered_map>
#include <vector>

#include "Auxiliary.h"

namespace Allergens {
namespace {

using Table = std::unordered_map<std::string, std::vector<std::string>>;

// Дополнительные названия, в которых аллерген не назван прямо.
const Table kSynonyms = {
    {"wheat",
     {"flour", "soy sauce", "soya sauce", "beer", "penne", "fusilli",
      "tagliatelle", "linguine", "rigatoni", "farfalle", "lasagne", "lasagna",
      "orzo", "tortilla", "pastry", "ciabatta", "croissant", "bagel", "pretzel",
      "biscuit"}},
    {"fish", {"anchov", "worcestershire", "hake", "pollock", "sea bream"}},
    {"anchovy", {"anchovies", "worcestershire"}},
    {"milk", {"custard", "creme fraiche", "paneer", "parmigiano", "gruy"}},
    {"hazelnut", {"hazlenut", "chestnut"}},
    {"egg", {"meringue"}},
    {"almond", {"marzipan"}},
};

// Фразы, которые содержат слово, но не содержат сам аллерген.
const Table kExceptions = {
    {"egg", {"eggplant", "egg plant", "reggiano"}},
    {"bread", {"gingerbread spice"}},
    {"milk",
     {"coconut milk", "almond milk", "soy milk", "soya milk", "oat milk",
      "rice milk"}},
    {"cream", {"coconut cream", "cream of tartar"}},
    {"butter",
     {"peanut butter", "almond butter", "cocoa butter", "butternut",
      "butter beans", "butterbeans"}},
    {"wheat",
     {"buckwheat", "rice flour", "corn flour", "cornflour", "almond flour",
      "coconut flour", "chickpea flour", "gram flour", "potato flour",
      "tapioca flour", "rice noodle", "corn tortilla", "ginger beer"}},
    {"noodle", {"rice noodle"}},
};

std::string erase_phrases(std::string text, const std::string& keyword) {
  const auto found = kExceptions.find(keyword);
  if (found == kExceptions.end()) {
    return text;
  }
  for (const std::string& phrase : found->second) {
    for (auto at = text.find(phrase); at != std::string::npos;
         at = text.find(phrase)) {
      text.replace(at, phrase.size(), " ");
    }
  }
  return text;
}

}  // namespace

bool matches(const std::string& ingredient_name, const std::string& keyword) {
  const std::string key = Auxiliary::lower(keyword);
  const std::string name =
      erase_phrases(Auxiliary::lower(ingredient_name), key);
  if (Auxiliary::contains_ci(name, key)) {
    return true;
  }
  const auto synonyms = kSynonyms.find(key);
  if (synonyms != kSynonyms.end()) {
    for (const std::string& synonym : synonyms->second) {
      if (Auxiliary::contains_ci(name, synonym)) {
        return true;
      }
    }
  }
  return false;
}

}  // namespace Allergens
