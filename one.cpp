#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <map>
#include <cmath>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <numeric>
#include <cctype>

using namespace std;

// Simple JSON parser for this specific format
map<string, map<string, string>> parseSimpleJSON(const string& jsonStr) {
    map<string, map<string, string>> result;
    string currentKey;
    map<string, string> currentObject;
    
    size_t pos = 0;
    while (pos < jsonStr.size()) {
        // Find next quote
        size_t quotePos = jsonStr.find('"', pos);
        if (quotePos == string::npos) break;
        
        // Find end of key
        size_t endQuotePos = jsonStr.find('"', quotePos + 1);
        if (endQuotePos == string::npos) break;
        
        string key = jsonStr.substr(quotePos + 1, endQuotePos - quotePos - 1);
        
        // Find colon
        size_t colonPos = jsonStr.find(':', endQuotePos);
        if (colonPos == string::npos) break;
        
        // Find value start
        size_t valueStart = jsonStr.find_first_of("{\"", colonPos);
        if (valueStart == string::npos) break;
        
        if (jsonStr[valueStart] == '{') {
            // Object value
            size_t braceEnd = jsonStr.find('}', valueStart);
            if (braceEnd == string::npos) break;
            
            string objectContent = jsonStr.substr(valueStart + 1, braceEnd - valueStart - 1);
            map<string, string> subObject;
            
            size_t subPos = 0;
            while (subPos < objectContent.size()) {
                size_t subQuote = objectContent.find('"', subPos);
                if (subQuote == string::npos) break;
                
                size_t subEndQuote = objectContent.find('"', subQuote + 1);
                if (subEndQuote == string::npos) break;
                
                string subKey = objectContent.substr(subQuote + 1, subEndQuote - subQuote - 1);
                
                size_t subColon = objectContent.find(':', subEndQuote);
                if (subColon == string::npos) break;
                
                size_t subValueStart = objectContent.find('"', subColon);
                if (subValueStart == string::npos) break;
                
                size_t subValueEnd = objectContent.find('"', subValueStart + 1);
                if (subValueEnd == string::npos) break;
                
                string subValue = objectContent.substr(subValueStart + 1, subValueEnd - subValueStart - 1);
                
                subObject[subKey] = subValue;
                subPos = subValueEnd + 1;
            }
            
            // Convert subObject to string representation for storage
            for (const auto& pair : subObject) {
                result[key][pair.first] = pair.second;
            }
            
            pos = braceEnd + 1;
        } else {
            // String value
            size_t valueEnd = jsonStr.find('"', valueStart + 1);
            if (valueEnd == string::npos) break;
            
            string value = jsonStr.substr(valueStart + 1, valueEnd - valueStart - 1);
            result["root"][key] = value;
            
            pos = valueEnd + 1;
        }
    }
    
    return result;
}

// Function to convert a string from a given base to decimal
long long convertToDecimal(const string& value, int base) {
    long long decimal = 0;
    long long power = 1;
    
    for (int i = value.length() - 1; i >= 0; i--) {
        char c = value[i];
        int digit;
        
        if (isdigit(c)) {
            digit = c - '0';
        } else if (isalpha(c)) {
            digit = toupper(c) - 'A' + 10;
        } else {
            throw runtime_error("Invalid character in number");
        }
        
        if (digit >= base) {
            throw runtime_error("Digit exceeds base value");
        }
        
        decimal += digit * power;
        power *= base;
        
        // Check for overflow
        if (decimal < 0) {
            throw runtime_error("Number too large for long long");
        }
    }
    
    return decimal;
}

// Function to perform Lagrange interpolation
long long lagrangeInterpolation(const vector<pair<long long, long long>>& points, long long x = 0) {
    int n = points.size();
    long long result = 0;
    
    for (int i = 0; i < n; i++) {
        long long term = points[i].second;
        
        for (int j = 0; j < n; j++) {
            if (i != j) {
                // (x - xj) / (xi - xj)
                long long numerator = (x - points[j].first);
                long long denominator = (points[i].first - points[j].first);
                
                if (denominator == 0) {
                    throw runtime_error("Duplicate x values found");
                }
                
                term = term * numerator / denominator;
            }
        }
        
        result += term;
    }
    
    return result;
}

int main() {
    try {
        // Read JSON from file
        ifstream file("input.json");
        if (!file.is_open()) {
            cerr << "Error: Could not open input.json" << endl;
            return 1;
        }
        
        stringstream buffer;
        buffer << file.rdbuf();
        string jsonStr = buffer.str();
        file.close();
        
        // Parse JSON using our simple parser
        auto parsedData = parseSimpleJSON(jsonStr);
        
        // Extract n and k
        int n = stoi(parsedData["keys"]["n"]);
        int k = stoi(parsedData["keys"]["k"]);
        
        cout << "n: " << n << ", k: " << k << endl;
        
        // Collect and decode points
        vector<pair<long long, long long>> points;
        
        for (int i = 1; i <= n; i++) {
            string key = to_string(i);
            if (parsedData.find(key) != parsedData.end()) {
                int x = i; // x is the key (1, 2, 3, ...)
                string baseStr = parsedData[key]["base"];
                string valueStr = parsedData[key]["value"];
                
                int base = stoi(baseStr);
                long long y = convertToDecimal(valueStr, base);
                
                points.emplace_back(x, y);
                cout << "Point " << i << ": x=" << x << ", y=" << y 
                     << " (base " << base << ": " << valueStr << ")" << endl;
            }
        }
        
        // We need at least k points for interpolation
        if (points.size() < k) {
            cerr << "Error: Only " << points.size() << " points found, but k = " << k << " required" << endl;
            return 1;
        }
        
        // Use only the first k points for interpolation
        if (points.size() > k) {
            points.resize(k);
            cout << "Using first " << k << " points for interpolation" << endl;
        }
        
        // Perform Lagrange interpolation to find the secret (c = f(0))
        long long secret = lagrangeInterpolation(points, 0);
        
        cout << "\nSecret (c) = " << secret << endl;
        
    } catch (const exception& e) {
        cerr << "Error: " << e.what() << endl;
        return 1;
    }
    
    return 0;
}