#include <print>
#include <string>
#include <utility>

#include "unique_ptr.hpp"

// A passenger reports whether it was copied or moved, so the output shows
// what the forwarding constructor of UniquePtr passed on to Elevator
class Passenger
{
public:
    explicit Passenger(std::string name) : name_{std::move(name)}
    {
    }

    Passenger(const Passenger& other) : name_{other.name_}
    {
        std::println("  Passenger {} COPIED", name_);
    }

    Passenger(Passenger&& other) noexcept : name_{std::move(other.name_)}
    {
        std::println("  Passenger {} MOVED", name_);
    }

    const std::string& name() const
    {
        return name_;
    }

private:
    std::string name_;
};

class Elevator
{
public:
    explicit Elevator(int top_floor) : top_floor_{top_floor}, rider_{"nobody"}
    {
        std::println("  Elevator(top {}) built empty", top_floor_);
    }

    // Two overloads: which one runs depends only on the value category
    // of the Passenger argument - exactly what perfect forwarding preserves
    Elevator(int top_floor, const Passenger& rider) : top_floor_{top_floor}, rider_{rider}
    {
        std::println("  Elevator(top {}) built, {} boarded by copy", top_floor_, rider_.name());
    }

    Elevator(int top_floor, Passenger&& rider) : top_floor_{top_floor}, rider_{std::move(rider)}
    {
        std::println("  Elevator(top {}) built, {} boarded by move", top_floor_, rider_.name());
    }

    ~Elevator()
    {
        std::println("  Elevator(top {}) with {} destroyed", top_floor_, rider_.name());
    }

    bool go_to(int requested)
    {
        if (requested < 1 || requested > top_floor_) {
            return false;
        }
        current_floor_ = requested;
        return true;
    }

    int current_floor() const
    {
        return current_floor_;
    }

    int top_floor() const
    {
        return top_floor_;
    }

    const std::string& rider() const
    {
        return rider_.name();
    }

private:
    int current_floor_{1};
    int top_floor_;
    Passenger rider_;
};

int main()
{
    std::println("1. lvalue passenger is forwarded as lvalue (expect COPIED):");
    Passenger kate{"Kate"};
    UniquePtr<Elevator> lift{10, kate};
    std::println("  kate still has her name: {}", kate.name());

    std::println("2. temporary passenger is forwarded as rvalue (expect MOVED):");
    UniquePtr<Elevator> cargo{5, Passenger{"Bob"}};

    std::println("3. std::move on a named passenger is forwarded as rvalue (expect MOVED):");
    Passenger ann{"Ann"};
    UniquePtr<Elevator> service{3, std::move(ann)};

    std::println("4. one argument reaches the one-argument constructor:");
    UniquePtr<Elevator> spare{7};

    std::println("5. operator* and get:");
    bool accepted = (*lift).go_to(7);
    std::println("  lift.go_to(7) -> {}, floor {}", accepted, (*lift).current_floor());
    std::println("  cargo.get()->rider() = {}", cargo.get()->rider());

    std::println("6. move construction: cargo -> moved_cargo:");
    UniquePtr<Elevator> moved_cargo{std::move(cargo)};
    std::println("  cargo empty: {}, moved_cargo top = {}", cargo.get() == nullptr, (*moved_cargo).top_floor());

    std::println("7. move assignment: spare = std::move(service), the old spare is destroyed:");
    spare = std::move(service);
    std::println("  spare rider = {}, service empty: {}", (*spare).rider(), service.get() == nullptr);

    std::println("8. detach lift, then give the raw pointer to another UniquePtr with reset:");
    Elevator* raw = lift.detach();
    std::println("  lift empty: {}, raw floor = {}", lift.get() == nullptr, raw->current_floor());
    UniquePtr<Elevator> new_owner;
    new_owner.reset(raw);
    std::println("  new_owner floor = {}", (*new_owner).current_floor());

    std::println("9. reset() with no argument destroys the elevator right now:");
    new_owner.reset();
    std::println("  new_owner empty: {}", new_owner.get() == nullptr);

    std::println("end of main, remaining elevators are destroyed in reverse order:");
    return 0;
}
