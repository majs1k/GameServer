#include <iostream>
#include "Redis.h"

struct Key
{
    char key_[10];
};

int main()
{
    Redis redis;

    // Redis 연결
    redis.Connect("127.0.0.1", 6379);

    std::cout << "Redis Connected!" << std::endl;

    Key key;
    strcpy_s(key.key_, 10, "hello");

    // SET 테스트
    redis.Set("test_key", key.key_);

    // GET 테스트
    std::string value;

    if (redis.Get("test_key", value))
    {
        std::cout << "Get Value: " << value << std::endl;
    }

    return 0;
}
