#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include <userver/components/component_base.hpp>
#include <userver/storages/postgres/cluster.hpp>

namespace myservice {

struct TodoItem {
    std::int64_t id;
    std::string content;
    std::string created_at;
};

class TodoRepository final : public userver::components::ComponentBase {
   public:
    static constexpr std::string_view kName = "todo-repository";

    TodoRepository(const userver::components::ComponentConfig&,
                   const userver::components::ComponentContext&);

    static userver::yaml_config::Schema GetStaticConfigSchema();

    std::vector<TodoItem> ListTodos() const;
    TodoItem CreateTodo(const std::string& content) const;
    bool DeleteTodo(std::int64_t id) const;

   private:
    userver::storages::postgres::ClusterPtr pg_;
};

}  // namespace myservice
