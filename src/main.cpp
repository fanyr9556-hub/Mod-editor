#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/utils/web.hpp>
#include <Geode/utils/async.hpp>

using namespace geode::prelude;

class $modify(AIEditorUI, EditorUI) {
    struct Fields {
        async::TaskHolder<web::WebResponse> request;
    };

    bool init(LevelEditorLayer* layer) {
        if (!EditorUI::init(layer)) return false;

        if (auto menu = this->getChildByID("undo-menu")) {
            auto button = CCMenuItemSpriteExtra::create(
                ButtonSprite::create("IA"), this, menu_selector(AIEditorUI::onAI)
            );
            button->setID("ai-button"_spr);
            menu->addChild(button);
            menu->updateLayout();
        }
        return true;
    }

    void onAI(CCObject*) {
        auto key = Mod::get()->getSettingValue<std::string>("api-key");
        if (key.empty()) {
            FLAlertLayer::create("IA", "Pon tu API key en los ajustes del mod.", "OK")->show();
            return;
        }

        auto body = matjson::makeObject({
            {"model", "openai/gpt-oss-120b"},
            {"messages", std::vector<matjson::Value>{
                matjson::makeObject({
                    {"role", "system"},
                    {"content", "Disenas layouts de Geometry Dash. Responde en menos de 50 palabras."}
                }),
                matjson::makeObject({
                    {"role", "user"},
                    {"content", Mod::get()->getSettingValue<std::string>("prompt")}
                })
            }}
        });

        auto req = web::WebRequest();
        req.header("Authorization", "Bearer " + key);
        req.bodyJSON(body);

        m_fields->request.spawn(
            req.post("https://api.groq.com/openai/v1/chat/completions"),
            [](web::WebResponse res) {
                if (!res.ok()) {
                    auto error = fmt::format("Error {}", res.code());
                    FLAlertLayer::create("IA", error.c_str(), "OK")->show();
                    return;
                }
                auto json = res.json().unwrapOrDefault();
                auto text = json["choices"][0]["message"]["content"]
                    .asString().unwrapOr("Respuesta vacia");
                FLAlertLayer::create("IA", text.c_str(), "OK")->show();
            }
        );
    }
};
