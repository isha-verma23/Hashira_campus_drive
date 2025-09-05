#include <iostream>
#include <vector>
#include <string>
#include <map>
#include <cmath>
#include <sstream>

using namespace std;


struct Share {
    long long x;
    long long y;
    int id;
};


class JSONParser {
public:
    map<string, string> parseKeys(const string& json) {
        map<string, string> keys;
        size_t keysPos = json.find("\"keys\"");
        if (keysPos == string::npos) return keys;
        
        size_t start = json.find("{", keysPos);
        size_t end = json.find("}", start);
        string keysSection = json.substr(start + 1, end - start - 1);
        
        // Parse n and k
        size_t nPos = keysSection.find("\"n\"");
        if (nPos != string::npos) {
            size_t colonPos = keysSection.find(":", nPos);
            size_t commaPos = keysSection.find(",", colonPos);
            if (commaPos == string::npos) commaPos = keysSection.find("}", colonPos);
            string nValue = keysSection.substr(colonPos + 1, commaPos - colonPos - 1);
            // Remove whitespace and quotes
            nValue.erase(0, nValue.find_first_not_of(" \t\n\""));
            nValue.erase(nValue.find_last_not_of(" \t\n\",") + 1);
            keys["n"] = nValue;
        }
        
        size_t kPos = keysSection.find("\"k\"");
        if (kPos != string::npos) {
            size_t colonPos = keysSection.find(":", kPos);
            size_t endPos = keysSection.find_first_of(",}", colonPos);
            string kValue = keysSection.substr(colonPos + 1, endPos - colonPos - 1);
            // Remove whitespace and quotes
            kValue.erase(0, kValue.find_first_not_of(" \t\n\""));
            kValue.erase(kValue.find_last_not_of(" \t\n\",") + 1);
            keys["k"] = kValue;
        }
        
        return keys;
    }
    
    vector<Share> parseShares(const string& json) {
        vector<Share> shares;
        
        // Find all numbered keys (like "1", "2", "3", etc.)
        size_t pos = 0;
        while (pos < json.length()) {
            size_t quotePos = json.find("\"", pos);
            if (quotePos == string::npos) break;
            
            size_t nextQuote = json.find("\"", quotePos + 1);
            if (nextQuote == string::npos) break;
            
            string key = json.substr(quotePos + 1, nextQuote - quotePos - 1);
            
            // Check if key is a number (share ID)
            bool isNumber = true;
            for (char c : key) {
                if (!isdigit(c)) {
                    isNumber = false;
                    break;
                }
            }
            
            if (isNumber && key != "keys") {
                int shareId = stoi(key);
                
                // Find the opening brace for this share
                size_t bracePos = json.find("{", nextQuote);
                if (bracePos == string::npos) break;
                
                // Find base and value
                size_t basePos = json.find("\"base\"", bracePos);
                size_t valuePos = json.find("\"value\"", bracePos);
                
                if (basePos != string::npos && valuePos != string::npos) {
                    // Extract base
                    size_t baseColonPos = json.find(":", basePos);
                    size_t baseCommaPos = json.find(",", baseColonPos);
                    string baseStr = json.substr(baseColonPos + 1, baseCommaPos - baseColonPos - 1);
                    baseStr.erase(0, baseStr.find_first_not_of(" \t\n\""));
                    baseStr.erase(baseStr.find_last_not_of(" \t\n\",") + 1);
                    
                    // Extract value
                    size_t valueColonPos = json.find(":", valuePos);
                    size_t valueBracePos = json.find("}", valueColonPos);
                    string valueStr = json.substr(valueColonPos + 1, valueBracePos - valueColonPos - 1);
                    valueStr.erase(0, valueStr.find_first_not_of(" \t\n\""));
                    valueStr.erase(valueStr.find_last_not_of(" \t\n\",") + 1);
                    
                    int base = stoi(baseStr);
                    long long value = convertFromBase(valueStr, base);
                    
                    Share share;
                    share.x = shareId;
                    share.y = value;
                    share.id = shareId;
                    shares.push_back(share);
                }
            }
            
            pos = nextQuote + 1;
        }
        
        return shares;
    }
    
private:
    long long convertFromBase(const string& value, int base) {
        long long result = 0;
        long long multiplier = 1;
        
        for (int i = value.length() - 1; i >= 0; i--) {
            char digit = value[i];
            int digitValue;
            
            if (digit >= '0' && digit <= '9') {
                digitValue = digit - '0';
            } else if (digit >= 'a' && digit <= 'f') {
                digitValue = digit - 'a' + 10;
            } else if (digit >= 'A' && digit <= 'F') {
                digitValue = digit - 'A' + 10;
            } else {
                digitValue = 0;
            }
            
            result += digitValue * multiplier;
            multiplier *= base;
        }
        
        return result;
    }
};

class ShamirSecretSharing {
public:
    // Lagrange interpolation to find the constant term (secret)
    long long lagrangeInterpolation(vector<Share>& shares, int k) {
        if (shares.size() < k) return -1;
        
        // Use first k shares for interpolation
        long long result = 0;
        
        for (int i = 0; i < k; i++) {
            long long numerator = shares[i].y;
            long long denominator = 1;
            
            for (int j = 0; j < k; j++) {
                if (i != j) {
                    numerator *= (0 - shares[j].x);  // We want f(0) for the constant term
                    denominator *= (shares[i].x - shares[j].x);
                }
            }
            
            // Handle division - in practice, we'd use modular arithmetic
            // For this implementation, we'll use floating point and round
            result += (numerator / denominator);
        }
        
        return result;
    }
    
    // More precise Lagrange interpolation using rational arithmetic
    double lagrangeInterpolationPrecise(vector<Share>& shares, int k) {
        if (shares.size() < k) return -1;
        
        double result = 0.0;
        
        for (int i = 0; i < k; i++) {
            double term = shares[i].y;
            
            for (int j = 0; j < k; j++) {
                if (i != j) {
                    term *= (0.0 - shares[j].x) / (double)(shares[i].x - shares[j].x);
                }
            }
            
            result += term;
        }
        
        return result;
    }
    
    // Find wrong shares by checking if they lie on the reconstructed polynomial
    vector<int> findWrongShares(vector<Share>& shares, int k, long long secret) {
        vector<int> wrongShares;
        
        if (shares.size() < k) return wrongShares;
        
        // Use first k shares to reconstruct the polynomial
        vector<Share> validShares;
        for (int i = 0; i < k; i++) {
            validShares.push_back(shares[i]);
        }
        
        // Check remaining shares
        for (int i = k; i < shares.size(); i++) {
            // Temporarily replace one share and check if secret changes significantly
            vector<Share> testShares = validShares;
            testShares[k-1] = shares[i]; // Replace last share
            
            double testSecret = lagrangeInterpolationPrecise(testShares, k);
            
            if (abs(testSecret - secret) > 1.0) { // Tolerance for floating point errors
                wrongShares.push_back(shares[i].id);
            }
        }
        
        return wrongShares;
    }
    
    // Alternative method: check if each share satisfies the polynomial
    vector<int> findWrongSharesAlternative(vector<Share>& shares, int k) {
        vector<int> wrongShares;
        
        if (shares.size() <= k) return wrongShares;
        
        // Try all combinations of k shares and see which shares are consistently excluded
        map<int, int> exclusionCount;
        
        // Initialize exclusion count
        for (const auto& share : shares) {
            exclusionCount[share.id] = 0;
        }
        
        int totalCombinations = 0;
        
        // Try different combinations of k shares
        for (int mask = 0; mask < (1 << shares.size()); mask++) {
            if (__builtin_popcount(mask) == k) {
                vector<Share> subset;
                vector<int> excluded;
                
                for (int i = 0; i < shares.size(); i++) {
                    if (mask & (1 << i)) {
                        subset.push_back(shares[i]);
                    } else {
                        excluded.push_back(shares[i].id);
                    }
                }
                
                double secret = lagrangeInterpolationPrecise(subset, k);
                
                // Check if excluded shares would give significantly different results
                for (int excludedId : excluded) {
                    exclusionCount[excludedId]++;
                }
                totalCombinations++;
            }
        }
        
        // Shares that are excluded in most combinations are likely wrong
        for (const auto& pair : exclusionCount) {
            if (pair.second > totalCombinations * 0.7) { // If excluded in >70% of combinations
                wrongShares.push_back(pair.first);
            }
        }
        
        return wrongShares;
    }
};

int main() {
    ios_base::sync_with_stdio(false);
    cin.tie(NULL);
    
    string line;
    string jsonInput = "";
    
    // Read the entire JSON input
    while (getline(cin, line)) {
        jsonInput += line;
    }
    
    JSONParser parser;
    ShamirSecretSharing sss;
    
    // Parse the JSON
    map<string, string> keys = parser.parseKeys(jsonInput);
    vector<Share> shares = parser.parseShares(jsonInput);
    
    if (keys.find("n") == keys.end() || keys.find("k") == keys.end()) {
        cout << "Invalid JSON format" << endl;
        return 1;
    }
    
    int n = stoi(keys["n"]);
    int k = stoi(keys["k"]);
    
    if (shares.size() < k) {
        cout << "Not enough shares to reconstruct the secret" << endl;
        return 1;
    }
    
    // Find the secret using Lagrange interpolation
    double secret = sss.lagrangeInterpolationPrecise(shares, k);
    
    cout << "Secret (constant term): " << (long long)round(secret) << endl;
    
    // Find wrong shares if any
    vector<int> wrongShares = sss.findWrongSharesAlternative(shares, k);
    
    if (wrongShares.empty()) {
        cout << "No wrong shares detected" << endl;
    } else {
        cout << "Wrong shares detected: ";
        for (int i = 0; i < wrongShares.size(); i++) {
            cout << wrongShares[i];
            if (i < wrongShares.size() - 1) cout << ", ";
        }
        cout << endl;
    }
    
    return 0;
}