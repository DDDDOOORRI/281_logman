// Project Identifier: 01BD41C3BF016AD7E8B6F837DF18926EC3251350

#include "logman.hpp"
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <algorithm>
#include <cctype>

//for saving memory, change all size_t to uint32 if possible, we create a new overtime
inline std::string LogManager::makealltolower(const std::string& s) const {
    std::string lowerca;

    lowerca.reserve(s.length());
    for (char c : s) {
        lowerca += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return lowerca;
}

inline uint64_t LogManager::revisets(const std::string& ts) const {//12:34:56:78:90 -> 1234567890

    uint64_t numts = 0;
    for(char c : ts){
        if(c >= '0' && c <= '9'){
            numts = numts * 10 + static_cast<uint64_t>(c - '0');
        }
    }
    return numts;
}

void LogManager::readinputfile(const std::string& filename) {
    std::ifstream in(filename);
    
    if (!in.is_open()) {
        throw std::runtime_error("Could not open log file: " + filename);
    }

    std::string line;
    size_t entryID = 0;
    
    while (std::getline(in, line)) {//cannot change to uin32 since using find() func
        size_t position1 = line.find('|');
        if (position1 == std::string::npos) continue;
        
        size_t position2 = line.find('|', position1 + 1);
        if (position2 == std::string::npos) continue;


        LogEntry entry;

        entry.timestamp_str = line.substr(0, position1);
        entry.category = line.substr(position1 + 1, position2 - position1 - 1);
        entry.message = line.substr(position2 + 1);
        entry.timestamp = revisets(entry.timestamp_str);
        entry.entryID = entryID++;

        masterLog.push_back(std::move(entry));
    }
    in.close();
    
    std::cout << masterLog.size() << " entries read\n";

    // Sort masterLog by timestamp, category (case-insensitive), then entryID
    std::sort(masterLog.begin(), masterLog.end(), [](const LogEntry& a, const LogEntry& b) {

        if(a.timestamp != b.timestamp){
            return a.timestamp < b.timestamp;
        }
        // Compare categories case-insensitively inline - avoid creating strings
        const std::string& cat_a = a.category;
        const std::string& cat_b = b.category;

        size_t len = std::min(cat_a.length(), cat_b.length());

        for (size_t i = 0; i < len; ++i) {

            char lower_a = static_cast<char>(std::tolower(static_cast<unsigned char>(cat_a[i])));
            char lower_b = static_cast<char>(std::tolower(static_cast<unsigned char>(cat_b[i])));

            if (lower_a != lower_b) {
                return lower_a < lower_b;
            }
        }

        if (cat_a.length() != cat_b.length()) {
            return cat_a.length() < cat_b.length();
        }
        return a.entryID < b.entryID;
    });

    // Build sortedIndices: entryID -> sorted index
    sortedIndices.resize(masterLog.size());

    for (uint32_t i = 0; i < static_cast<uint32_t>(masterLog.size()); ++i) {
        sortedIndices[masterLog[i].entryID] = i;
    }

    for (uint32_t i = 0; i < static_cast<uint32_t>(masterLog.size()); ++i) {
        const auto& entry = masterLog[i];
        
        // Category c
        std::string c = makealltolower(entry.category);
        mapforcategory[c].push_back(i);

        // Keyword k
        breakforkeyword(entry.category, i);
        breakforkeyword(entry.message, i);
    }
}

void LogManager::breakforkeyword(const std::string& text, size_t sorted_idx) {
    std::string keys;
    keys.reserve(32);
    
    for (char c : text) {

        if (std::isalnum(static_cast<unsigned char>(c))) {
            keys += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        } else {
            if (!keys.empty()) {
                auto& vec = keywordMap[keys];
                if (vec.empty() || vec.back() != static_cast<uint32_t>(sorted_idx)) {
                    vec.push_back(static_cast<uint32_t>(sorted_idx));
                }
                keys.clear();
            }
        }
    }
    if (!keys.empty()) {
        auto& vec = keywordMap[keys];
        if (vec.empty() || vec.back() != static_cast<uint32_t>(sorted_idx)) {
            vec.push_back(static_cast<uint32_t>(sorted_idx));
        }
    }
}

void LogManager::run() {
    std::string line;
    
    do {
        std::cout << "% ";
        std::cout.flush();
        
        if (!std::getline(std::cin, line)) {
            break;
        }

        if (std::cin.fail()) {
            std::cerr << "cin entered fail state: exiting\n";
            exit(1);
        }

        if (line.empty()) {
            continue;
        }

        char cmd = line[0];
        
        // Get args - handle the required space after command
        std::string args;
        if(line.length() > 2 && line[1] == ' '){
            args = line.substr(2);

        }else if(line.length() > 1 && line[1] != ' '){
            args = line.substr(1);
        }

        switch (cmd) {
            case '#':
                break;

                //for ts, check how overmemory
            case 't':
                t_tssearch(args);
                break;
            case 'm':
                m_tsmatch(args);
                break;

                //searchings 
            case 'c':
                category_search(args);
                break;
            case 'k':
                keyword_search(args);

                break;
            case 'a':
                aappend(args);
                break;
            case 'r':
                recappend();
                break;
            case 'd':
                delete_function(args);
                break;

                //begin end
            case 'b':
                beggining_move(args);
                break;
            case 'e':
                endding_move(args);
                break;

            case 's':
                s_sort_excerptlist();
                break;
            case 'l':
                l_clear_excerptlist();
                break;

            case 'p':
                pprint_elist();
                break;
            case 'g':
                gprint_rec();
                break;
            case 'q':
                return;
            default:
                break;
        }
    } while (true);
}

void LogManager::t_tssearch(const std::string& args) {

    size_t pipe_pos = args.find('|');
    if (pipe_pos == std::string::npos) {
        return;
    }
    
    std::string a = args.substr(0, pipe_pos);
    std::string bb = args.substr(pipe_pos + 1);
    
    // Trim spaces for timestamp parsing
    while (!a.empty() && (a.back() == ' ' || a.back() == '\t')) {
        a.pop_back();
    }
    while (!bb.empty() && (bb.front() == ' ' || bb.front() == '\t')) {
        bb.erase(0, 1);
    }
    while (!bb.empty() && (bb.back() == ' ' || bb.back() == '\t')) {
        bb.pop_back();
    }
    
    if ((a.length() != 14)||(bb.length() != 14)) {return;}

    uint64_t ts1 = revisets(a);
    uint64_t ts2 = revisets(bb);

    lastSearchResults.clear();
    hasSearch = true;

    // Binary search for range
    auto startposs = std::lower_bound(masterLog.begin(), masterLog.end(), ts1, [](const LogEntry& entry, uint64_t val) {
            return entry.timestamp < val;
        });
    
    auto endposs = std::upper_bound(masterLog.begin(), masterLog.end(), ts2, [](uint64_t val, const LogEntry& entry) {
            return val < entry.timestamp;
        });

    uint32_t count = static_cast<uint32_t>(endposs - startposs);
    lastSearchResults.reserve(count);
    for (auto it = startposs; it != endposs; ++it) {
        lastSearchResults.push_back(static_cast<uint32_t>(it - masterLog.begin()));
    }

    std::cout << "Timestamps search: " << count << " entries found\n";
}

void LogManager::m_tsmatch(const std::string& args) {
    const char* start = args.c_str();
    const char* end = start + args.length();
    //we need to check length
    
    while (start < end && (*start == ' ' || *start == '\t')) ++start;
    while (end > start && (*(end-1) == ' ' || *(end-1) == '\t')) --end;
    
    size_t len = static_cast<size_t>(end - start);
    if (len != 14) {
        return;
    }
    
    std::string ts_str(start, len);
    uint64_t ts = revisets(ts_str);
    
    lastSearchResults.clear();
    hasSearch = true;
    
    // Binary search for exact matches
    auto startposs2 = std::lower_bound(masterLog.begin(), masterLog.end(), ts,
        [](const LogEntry& entry, uint64_t val) {
            return entry.timestamp < val;
        });
    
    auto endposs2 = std::upper_bound(masterLog.begin(), masterLog.end(), ts,
        [](uint64_t val, const LogEntry& entry) {
            return val < entry.timestamp;
        });
    
    uint32_t resultnum = static_cast<uint32_t>(endposs2 - startposs2);
    lastSearchResults.reserve(resultnum);

    for (auto it = startposs2; it != endposs2; ++it) {
        lastSearchResults.push_back(static_cast<uint32_t>(it - masterLog.begin()));
    }
    
    std::cout << "Timestamp search: " << resultnum << " entries found\n";
}

void LogManager::category_search(const std::string& args) {
    // NO TRIMMING - treat "ab" and "ab " as different categories
    lastSearchResults.clear();
    hasSearch = true;
    
    if (args.empty()) {
        std::cout << "Category search: 0 entries found\n";
        return;
    }
    
    std::string c2 = makealltolower(args);
    
    auto it = mapforcategory.find(c2);
    if (it != mapforcategory.end()) {
        lastSearchResults = it->second;
    }

    std::cout << "Category search: " << lastSearchResults.size() << " entries found\n";
}

void LogManager::keyword_search(const std::string& args) {

    std::vector<std::string> kresults;
    kresults.reserve(10);
    
    std::string keyss2;
    keyss2.reserve(32);
    
    for (char c : args) {
        if (std::isalnum(static_cast<unsigned char>(c))) {
            keyss2 += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        } else {
            if (!keyss2.empty()) {
                kresults.push_back(std::move(keyss2));
                keyss2.clear();
            }
        }
    }
    if (!keyss2.empty()) {
        kresults.push_back(std::move(keyss2));
    }

    lastSearchResults.clear();
    hasSearch = true;
    
    if (kresults.empty()) {
        std::cout << "Keyword search: 0 entries found\n";
        return;
    }

    auto it = keywordMap.find(kresults[0]);
    if (it == keywordMap.end()) {
        std::cout << "Keyword search: 0 entries found\n";
        return;
    }
    
    lastSearchResults = it->second;

    for (size_t i = 1; i < kresults.size(); ++i) {
        auto nextposs = keywordMap.find(kresults[i]);
        
        if (nextposs == keywordMap.end()) {
            lastSearchResults.clear();
            break;
        }
        
        std::vector<uint32_t> intersection;
        uint32_t estimate = static_cast<uint32_t>(std::min(lastSearchResults.size(), nextposs->second.size()));
        intersection.reserve(estimate);
        
        std::set_intersection(lastSearchResults.begin(), lastSearchResults.end(), nextposs->second.begin(), nextposs->second.end(), std::back_inserter(intersection));
        
        lastSearchResults = std::move(intersection);
        
        if (lastSearchResults.empty()) {
            break;
        }
    }

    std::cout << "Keyword search: " << lastSearchResults.size() << " entries found\n";
}

void LogManager::aappend(const std::string& args) {
    uint32_t entryID = 0;
    
    bool valid = false;
    for (char c : args) {
        if (c >= '0' && c <= '9') {
            entryID = entryID * 10 + static_cast<uint32_t>(c - '0');
            valid = true;
            
        } else if (c == ' ' || c == '\t') {
            if (valid) break;
        } else {
            return;
        }
    }
    
    if (!valid || entryID >= static_cast<uint32_t>(sortedIndices.size())) {
        return;
    }

    excerptList.push_back(entryID);
    std::cout << "log entry " << entryID << " appended\n";
}

void LogManager::recappend() {
    if (!hasSearch) {
        return;
    }

    uint32_t oldSize = static_cast<uint32_t>(excerptList.size());
    excerptList.reserve(oldSize + static_cast<uint32_t>(lastSearchResults.size()));
    
    for (uint32_t sorted_idx : lastSearchResults) {
        excerptList.push_back(static_cast<uint32_t>(masterLog[sorted_idx].entryID));
    }
    
    std::cout << lastSearchResults.size() << " log entries appended\n";
}

void LogManager::delete_function(const std::string& args) {
    uint32_t idx = 0;
    bool valid = false;
    
    for (char c : args) {
        if (c >= '0' && c <= '9') {
            idx = idx * 10 + static_cast<uint32_t>(c - '0');
            valid = true;
        } else if (c == ' ' || c == '\t') {
            if (valid) break;
        } else {
            return;
        }
    }
    
    if (!valid || idx >= static_cast<uint32_t>(excerptList.size())) {
        return;
    }

    excerptList.erase(excerptList.begin() + idx);
    std::cout << "Deleted excerpt list entry " << idx << "\n";
}

void LogManager::beggining_move(const std::string& args) {
    uint32_t idx = 0;
    bool valid = false;
    
    for (char c : args) {
        if (c >= '0' && c <= '9') {
            idx = idx * 10 + static_cast<uint32_t>(c - '0');
            valid = true;
        } else if (c == ' ' || c == '\t') {
            if (valid) break;
        } else {
            return;
        }
    }
    
    if (!valid || idx >= static_cast<uint32_t>(excerptList.size())) {
        return;
    }

    std::rotate(excerptList.begin(), excerptList.begin() + idx, excerptList.begin() + idx + 1);

    std::cout << "Moved excerpt list entry " << idx << "\n";
}

void LogManager::endding_move(const std::string& args) {

    uint32_t idx = 0;
    bool valid = false;
    
    for (char c : args) {
        if (c >= '0' && c <= '9') {
            idx = idx * 10 + static_cast<uint32_t>(c - '0');
            valid = true;
        } else if (c == ' ' || c == '\t') {
            if (valid) break;
        } else {
            return;
        }
    }
    
    if (!valid || idx >= static_cast<uint32_t>(excerptList.size())) {
        return;
    }

    // try to save time and memory by roteting
    std::rotate(excerptList.begin() + idx, excerptList.begin() + idx + 1, excerptList.end());
    
    std::cout << "Moved excerpt list entry " << idx << "\n";
}

void LogManager::s_sort_excerptlist() {

    if (excerptList.empty()) {//check empty
        std::cout << "excerpt list sorted\n";
        std::cout << "(previously empty)\n";
        return;
    }

    std::cout << "excerpt list sorted\n";
    std::cout << "previous ordering:\n";

    uint32_t sorted_idx = sortedIndices[excerptList[0]];
    const auto& entry = masterLog[sorted_idx];

    std::cout << "0|" << entry.entryID << "|" << entry.timestamp_str << "|" << entry.category << "|" << entry.message << "\n";

    //check size of excerptlist before, but i think we still need print ... even if size is 1
    //if (excerptList.size() > 1) {
    std::cout << "...\n";

    sorted_idx = sortedIndices[excerptList.back()];
    const auto& last_entry = masterLog[sorted_idx];
    std::cout << (excerptList.size() - 1) << "|" << last_entry.entryID << "|" << last_entry.timestamp_str << "|" << last_entry.category << "|" << last_entry.message << "\n";
    //}

    // Sort by sorted index (which is already in correct order)
    std::sort(excerptList.begin(), excerptList.end(), 
        [this](uint32_t a, uint32_t b) {
            return sortedIndices[a] < sortedIndices[b];
        });

    std::cout << "new ordering:\n";
    
    sorted_idx = sortedIndices[excerptList[0]];
    const auto& first = masterLog[sorted_idx];
    
    std::cout << "0|" << first.entryID << "|" << first.timestamp_str << "|" << first.category << "|" << first.message << "\n";

    //if (excerptList.size() > 1) {
    std::cout << "...\n";
    sorted_idx = sortedIndices[excerptList.back()];
    const auto& last = masterLog[sorted_idx];
    std::cout << (excerptList.size() - 1) << "|" << last.entryID << "|" << last.timestamp_str << "|" << last.category << "|" << last.message << "\n";
    //}
}

void LogManager::l_clear_excerptlist() {
    if (excerptList.empty()) {
        std::cout << "excerpt list cleared\n(previously empty)\n";
        return;
    }

    std::cout << "excerpt list cleared\nprevious contents:\n";
    
    uint32_t sorted_idx = sortedIndices[excerptList[0]];
    const auto& entry = masterLog[sorted_idx];
    std::cout << "0|" << entry.entryID << "|" << entry.timestamp_str << "|" << entry.category << "|" << entry.message << "\n";
    
    std::cout << "...\n";
    sorted_idx = sortedIndices[excerptList.back()];
    const auto& last_entry = masterLog[sorted_idx];
    std::cout << (excerptList.size() - 1) << "|" << last_entry.entryID << "|" << last_entry.timestamp_str << "|" << last_entry.category << "|" << last_entry.message << "\n";
    
    excerptList.clear();
}

void LogManager::pprint_elist() {
    for (uint32_t i = 0; i < static_cast<uint32_t>(excerptList.size()); ++i) {
        uint32_t entryID = excerptList[i];
        uint32_t sorted_idx = sortedIndices[entryID];
        const auto& entry = masterLog[sorted_idx];
        
        std::cout << i << "|" << entry.entryID << "|" << entry.timestamp_str << "|" << entry.category << "|" << entry.message << "\n";
    }
}

void LogManager::gprint_rec() {
    if (!hasSearch) {
        return;
    }
    
    for (uint32_t sorted_idx : lastSearchResults) {
        const auto& entry = masterLog[sorted_idx];
        std::cout << entry.entryID << "|" << entry.timestamp_str << "|" << entry.category << "|" << entry.message << "\n";
    }
}

int main(int argc, char* argv[]) {
    std::ios_base::sync_with_stdio(false);
    
    if (argc == 2) {
        std::string arg = argv[1];
        if (arg == "-h" || arg == "--help") {
            std::cout << "Usage: " << argv[0] << " [-f|--file] <LOGFILE>\n";
            std::cout << "This program reads a log file and provides an interactive\n";
            std::cout << "prompt for managing log entries.\n";
            return 0;
        }
    }
    
    std::string filename;
    
    if (argc == 2) {
        filename = argv[1];
    } 
    else if (argc == 3) {
        std::string flag = argv[1];
        if (flag == "-f" || flag == "--file") {
            filename = argv[2];
        } else {
            std::cerr << "Usage: " << argv[0] << " [-f|--file] <LOGFILE>\n";
            return 1;
        }
    }
    else {
        std::cerr << "Usage: " << argv[0] << " [-f|--file] <LOGFILE>\n";
        return 1;
    }

    try {
        LogManager manager;
        manager.readinputfile(filename);
        manager.run();
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << "\n";
        return 1;
    }
}