// Project Identifier: 01BD41C3BF016AD7E8B6F837DF18926EC3251350

#ifndef LOGMANAGER_H
#define LOGMANAGER_H

#include <iostream>
#include <string>
#include <vector>
#include <unordered_map>
#include <cstdint>

struct LogEntry {
    uint64_t timestamp = 0; 
    std::string timestamp_str;
    std::string category;
    std::string message;
    size_t entryID = 0;
};

class LogManager {
public:
    void readinputfile(const std::string& filename);
    void run();

private:
    //be careful when using unordered since memory are limiteed 
    std::unordered_map<std::string, std::vector<uint32_t>> mapforcategory;  // category_lower -> sorted indices
    std::unordered_map<std::string, std::vector<uint32_t>> keywordMap;   // keyword -> sorted indices
    std::vector<LogEntry> masterLog;  // Sorted by timestamp, then category_lower, then entryID
    std::vector<uint32_t> sortedIndices;  // Maps entryID to index in masterLog
    std::vector<uint32_t> excerptList;  // Stores entryIDs
    

    std::vector<uint32_t> lastSearchResults; // Stores sorted indices from last search
    bool hasSearch = false;

    void t_tssearch(const std::string& args);
    void m_tsmatch(const std::string& args);

    void category_search(const std::string& args);
    void keyword_search(const std::string& args);

    void aappend(const std::string& args);
    void recappend();
    void delete_function(const std::string& args);

    void beggining_move(const std::string& args);
    void endding_move(const std::string& args);

    void s_sort_excerptlist();
    void l_clear_excerptlist();

    void pprint_elist();
    void gprint_rec();
    
    uint64_t revisets(const std::string& ts) const;
    void breakforkeyword(const std::string& text, size_t sorted_idx);
    std::string makealltolower(const std::string& s) const;
};

#endif