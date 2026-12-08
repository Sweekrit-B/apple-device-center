add_library(apple-transport src/BluetoothConnector.cpp src/LinuxL2CAPConnector.cpp)
target_include_directories(apple-transport PUBLIC include)
target_link_libraries(apple-transport PRIVATE bluetooth)