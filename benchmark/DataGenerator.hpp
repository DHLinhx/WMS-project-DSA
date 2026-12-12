#ifndef DATA_GENERATOR_HPP
#define DATA_GENERATOR_HPP

#include <cstdint>
#include <string>

#include "../persistence/CsvStorage.hpp"
class DataGenerator {
public:
  WarehouseData generate(int scale, int seed = 42);
};
#endif
