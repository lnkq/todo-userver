#include "todo_repository.hpp"

#include <userver/components/component_context.hpp>
#include <userver/storages/postgres/component.hpp>
#include <userver/storages/postgres/io/row_types.hpp>
#include <userver/yaml_config/merge_schemas.hpp>

namespace myservice {

namespace {
namespace pg = userver::storages::postgres;
constexpr auto kMaster = pg::ClusterHostType::kMaster;

constexpr const char* kCreateTable =
    "CREATE TABLE IF NOT EXISTS todo_items ("
    " id BIGSERIAL PRIMARY KEY,"
    " content TEXT NOT NULL,"
    " created_at TIMESTAMPTZ NOT NULL DEFAULT now()"
    ")";

constexpr const char* kList =
    "SELECT id, content,"
    " to_char(created_at at time zone 'utc', "
    "'YYYY-MM-DD\"T\"HH24:MI:SS.MS\"Z\"') AS created_at"
    " FROM todo_items ORDER BY id DESC";

constexpr const char* kInsert =
    "INSERT INTO todo_items (content) VALUES ($1)"
    " RETURNING id, content,"
    " to_char(created_at at time zone 'utc', "
    "'YYYY-MM-DD\"T\"HH24:MI:SS.MS\"Z\"') AS created_at";

constexpr const char* kDelete = "DELETE FROM todo_items WHERE id = $1";
}  // namespace

TodoRepository::TodoRepository(
    const userver::components::ComponentConfig& config,
    const userver::components::ComponentContext& context)
    : userver::components::ComponentBase(config, context),
      pg_(context.FindComponent<userver::components::Postgres>("postgres-db-1")
              .GetCluster()) {
    pg_->Execute(kMaster, kCreateTable);
}

userver::yaml_config::Schema TodoRepository::GetStaticConfigSchema() {
    return userver::yaml_config::MergeSchemas<
        userver::components::ComponentBase>(
        R"(
type: object
description: Postgres-backed todo repository.
additionalProperties: false
properties:
 task_processor:
   type: string
   description: Task processor for repository operations
)");
}

std::vector<TodoItem> TodoRepository::ListTodos() const {
    return pg_->Execute(kMaster, kList)
        .AsContainer<std::vector<TodoItem>>(pg::kRowTag);
}

TodoItem TodoRepository::CreateTodo(const std::string& content) const {
    return pg_->Execute(kMaster, kInsert, content)
        .AsSingleRow<TodoItem>(pg::kRowTag);
}

bool TodoRepository::DeleteTodo(std::int64_t id) const {
    return pg_->Execute(kMaster, kDelete, id).RowsAffected() > 0;
}

}  // namespace myservice
