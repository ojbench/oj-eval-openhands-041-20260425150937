#include <iostream>
#include <string>
#include "map.hpp"

int main() {
    sjtu::map<int, std::string> m;
    
    // Test basic insert
    m.insert(sjtu::pair<const int, std::string>(1, "one"));
    m.insert(sjtu::pair<const int, std::string>(2, "two"));
    m.insert(sjtu::pair<const int, std::string>(3, "three"));
    
    // Test operator[]
    m[4] = "four";
    
    // Test iteration
    for (auto it = m.begin(); it != m.end(); ++it) {
        std::cout << it->first << ": " << it->second << std::endl;
    }
    
    // Test find
    auto it = m.find(2);
    if (it != m.end()) {
        std::cout << "Found: " << it->second << std::endl;
    }
    
    // Test erase
    m.erase(m.find(2));
    
    std::cout << "Size: " << m.size() << std::endl;
    
    return 0;
}
