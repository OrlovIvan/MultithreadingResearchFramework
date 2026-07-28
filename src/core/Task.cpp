#include "tp/Task.h"

using namespace tpool;

TaskIDGenerator* TaskIDGenerator::ptr = nullptr;

Task::Task(std::function<void()> function, uint8_t priority, std::string description)
    : m_function(std::move(function)), m_priority(priority), m_description(description)
{
	m_state = TaskState::Created;
}
/*
class Secret
{
    class ConstructorKey
    {
        friend class SecretFactory;
    private:
        ConstructorKey() {};
        ConstructorKey(ConstructorKey const&)
            = default;
    };

public:
    //Whoever can provide a key has access:
    explicit Secret(std::string str,
        ConstructorKey) : data(std::move(str)) {
    }
private:
    //these stay private, since Secret itself has
    // no friends any more
    void addData(std::string const& moreData);
    std::string data;
};

class SecretFactory
{
public:
    Secret getSecret(std::string str) {
        return Secret{ std::move(str), {} };
        //OK, SecretFactory can access
    }
    // void modify(Secret& secret, 
    // std::string const& additionalData) {
    //   secret.addData(additionalData);   //ERROR:
    //       // void Secret::addData(const string&)
    //                                // is private
    // }
};

int main() {
    Secret s{ "foo?", {} };    //ERROR:
    // Secret::ConstructorKey::ConstructorKey()
    // is private
    SecretFactory sf;
    Secret s = sf.getSecret("moo!"); //OK
}*/