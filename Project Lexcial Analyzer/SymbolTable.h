#include <map>
#include <string>

struct Symbol {
    std::string name;
    int offset; // 相对于 $sp 的偏移
};

class SymbolTable {
private:
    std::map<std::string, Symbol> table;
    int currentOffset = 0;
public:
    void add(std::string name) {
        if (table.find(name) == table.end()) {
            table[name] = { name, currentOffset };
            currentOffset -= 4; // 每个 int 占 4 字节
        }
    }
    int getOffset(std::string name) { return table[name].offset; }
    bool exists(std::string name) { return table.count(name); }
};