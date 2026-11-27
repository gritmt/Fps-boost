#include <Geode/Geode.hpp>
#include <Geode/modify/CCMotionStreak.hpp>
#include <Geode/modify/CCParticleSystemQuad.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/ShaderLayer.hpp>

using namespace geode::prelude;

namespace {
    // Ajustes en memoria: se leen al entrar al nivel y en cada intento
    struct Settings {
        bool particles = true, glow = true, shaders = true;
        bool trails = true, shake = true, death = true, decoration = false;
        bool triggers = true;

        void load() {
            auto flag = [](char const* key) {
                return Mod::get()->getSettingValue<bool>(key);
            };
            particles = flag("no-particles");
            glow = flag("no-glow");
            shaders = flag("no-shaders");
            trails = flag("no-trails");
            shake = flag("no-shake");
            death = flag("no-death-effect");
            decoration = flag("no-decoration");
            triggers = flag("fast-triggers");
        }
    };

    Settings s_cfg;

    bool inLevel() {
        return PlayLayer::get() != nullptr;
    }

    // Decoracion oculta que se puede dejar quieta sin que se note.
    // Los objetos "padre de grupo" no se tocan porque sirven de centro.
    bool isIdle(GameObject* obj) {
        return obj->m_isHide && obj->m_objectType == GameObjectType::Decoration
            && !obj->m_hasGroupParent;
    }

    // Devuelve el grupo sin la decoracion oculta. Un grupo de un solo objeto
    // se respeta siempre, porque puede ser el objetivo de otro trigger.
    CCArray* activeOnly(CCArray* objects) {
        if (!objects || objects->count() < 2) return objects;
        unsigned int total = objects->count();
        unsigned int first = 0;
        while (first < total && !isIdle(static_cast<GameObject*>(objects->objectAtIndex(first)))) {
            first++;
        }
        if (first == total) return objects; // no hay nada que quitar

        auto result = CCArray::create();
        for (unsigned int i = 0; i < total; i++) {
            auto obj = static_cast<GameObject*>(objects->objectAtIndex(i));
            if (i < first || !isIdle(obj)) result->addObject(obj);
        }
        return result;
    }
}

// Opciones que se aplican al cargar cada objeto del nivel
class $modify(FpsPlayLayer, PlayLayer) {
    bool init(GJGameLevel* level, bool dontCreateObjects) {
        s_cfg.load();
        return PlayLayer::init(level, dontCreateObjects);
    }

    void resetLevel() {
        s_cfg.load();
        PlayLayer::resetLevel();
    }

    void addObject(GameObject* object) {
        if (object) {
            if (s_cfg.glow) object->m_hasNoGlow = true;
            if (s_cfg.particles) object->m_hasNoParticles = true;
            if (s_cfg.decoration && object->m_objectType == GameObjectType::Decoration) {
                object->m_isHide = true;
            }
        }
        PlayLayer::addObject(object);
    }
};

class $modify(FpsBaseLayer, GJBaseGameLayer) {
    void shakeCamera(float duration, float strength, float interval) {
        if (s_cfg.shake && inLevel()) return;
        GJBaseGameLayer::shakeCamera(duration, strength, interval);
    }

    // Triggers de movimiento
    void moveObjects(CCArray* objects, double dx, double dy, bool lockPlayerY) {
        if (s_cfg.triggers && inLevel()) {
            if (dx == 0.0 && dy == 0.0) return; // no hay nada que mover
            objects = activeOnly(objects);
        }
        GJBaseGameLayer::moveObjects(objects, dx, dy, lockPlayerY);
    }

    // Triggers de rotacion
    void rotateObjects(
        CCArray* objects, float rotation, CCPoint position, CCPoint offset,
        bool finished, bool unused
    ) {
        if (s_cfg.triggers && inLevel()) {
            if (!finished && rotation == 0.f && offset.x == 0.f && offset.y == 0.f) return;
            objects = activeOnly(objects);
        }
        GJBaseGameLayer::rotateObjects(objects, rotation, position, offset, finished, unused);
    }
};

class $modify(FpsParticles, CCParticleSystemQuad) {
    void draw() {
        if (s_cfg.particles && inLevel()) return;
        CCParticleSystemQuad::draw();
    }
};

class $modify(FpsStreak, CCMotionStreak) {
    void draw() {
        if (s_cfg.trails && inLevel()) return;
        CCMotionStreak::draw();
    }
};

class $modify(FpsShader, ShaderLayer) {
    void visit() {
        if (s_cfg.shaders && inLevel()) {
            // Dibuja el nivel directamente, sin efectos de pantalla
            this->CCNode::visit();
            return;
        }
        ShaderLayer::visit();
    }
};

class $modify(FpsPlayer, PlayerObject) {
    void playDeathEffect() {
        if (s_cfg.death && inLevel()) return;
        PlayerObject::playDeathEffect();
    }
};
