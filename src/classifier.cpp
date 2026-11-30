#include "classifier.hpp"
#include <algorithm>
#include <cctype>
#include <vector>
std::string ExpenseClassifier::classify(const std::string& description) {
    std::string s = description;
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c){ return static_cast<char>(std::tolower(c)); });
    const std::vector<std::pair<std::string,std::vector<std::string>>> rules = {
      {"Food",{"restaurant","cafe","coffee","lunch","dinner","breakfast","pizza","burger","grocery","groceries","food","swiggy","zomato"}},
      {"Transport",{"uber","ola","taxi","fuel","petrol","diesel","metro","bus","train","flight","transport"}},
      {"Housing",{"rent","mortgage","maintenance","electricity","water bill","internet","gas bill"}},
      {"Shopping",{"amazon","flipkart","clothes","shopping","shoes","electronics","store"}},
      {"Health",{"doctor","hospital","medicine","pharmacy","clinic","dental","health"}},
      {"Entertainment",{"movie","cinema","netflix","spotify","game","concert","subscription"}},
      {"Education",{"course","book","tuition","school","college","udemy","education"}},
      {"Utilities",{"mobile recharge","phone bill","broadband","utility"}}
    };
    for (const auto& [category, words] : rules)
      for (const auto& word : words)
        if (s.find(word) != std::string::npos) return category;
    return "Other";
}
