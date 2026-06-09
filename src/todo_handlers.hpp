#pragma once

#include <userver/components/component.hpp>
#include <userver/server/handlers/http_handler_base.hpp>

#include "todo_repository.hpp"

namespace myservice {

class TodoCollectionHandler final
    : public userver::server::handlers::HttpHandlerBase {
   public:
    static constexpr std::string_view kName = "handler-todo-collection";
    TodoCollectionHandler(const userver::components::ComponentConfig&,
                          const userver::components::ComponentContext&);
    std::string HandleRequest(
        userver::server::http::HttpRequest&,
        userver::server::request::RequestContext&) const override;

   private:
    const TodoRepository& repo_;
};

class TodoItemHandler final
    : public userver::server::handlers::HttpHandlerBase {
   public:
    static constexpr std::string_view kName = "handler-todo-item";
    TodoItemHandler(const userver::components::ComponentConfig&,
                    const userver::components::ComponentContext&);
    std::string HandleRequest(
        userver::server::http::HttpRequest&,
        userver::server::request::RequestContext&) const override;

   private:
    const TodoRepository& repo_;
};

}  // namespace myservice
