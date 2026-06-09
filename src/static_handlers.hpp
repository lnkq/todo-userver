#pragma once

#include <string>
#include <unordered_map>

#include <userver/components/component.hpp>
#include <userver/server/handlers/http_handler_base.hpp>

namespace myservice {

class IndexHandler final : public userver::server::handlers::HttpHandlerBase {
   public:
    static constexpr std::string_view kName = "handler-index";
    IndexHandler(const userver::components::ComponentConfig&,
                 const userver::components::ComponentContext&);
    static userver::yaml_config::Schema GetStaticConfigSchema();
    std::string HandleRequest(
        userver::server::http::HttpRequest&,
        userver::server::request::RequestContext&) const override;

   private:
    std::string html_;
};

class AssetsHandler final : public userver::server::handlers::HttpHandlerBase {
   public:
    static constexpr std::string_view kName = "handler-assets";
    AssetsHandler(const userver::components::ComponentConfig&,
                  const userver::components::ComponentContext&);
    static userver::yaml_config::Schema GetStaticConfigSchema();
    std::string HandleRequest(
        userver::server::http::HttpRequest&,
        userver::server::request::RequestContext&) const override;

   private:
    struct Asset {
        std::string body, content_type;
    };

    std::unordered_map<std::string, Asset> assets_;
};

}  // namespace myservice
