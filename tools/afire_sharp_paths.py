"""Shared paths for afire-sharp tooling (engine checkout + native interop)."""
from __future__ import annotations

import os
from pathlib import Path

SHARP_ROOT = Path(os.environ.get("AFIRE_SHARP_ROOT", Path(__file__).resolve().parents[1]))
ENGINE_ROOT = Path(os.environ.get("AFIRE_ENGINE_ROOT", SHARP_ROOT.parent / "afire"))

NATIVE_INCLUDE = SHARP_ROOT / "native/include"
NATIVE_SRC = SHARP_ROOT / "native/src"

INTEROP_H = NATIVE_INCLUDE / "afire/scripting/AfireInterop.h"
INTEROP_GEN_H = NATIVE_INCLUDE / "afire/scripting/AfireInteropComponentBindings.generated.h"
INTEROP_KINDS_H = NATIVE_INCLUDE / "afire/scripting/AfireInteropComponentKinds.h"
INTEROP_FACTORY_CPP = NATIVE_SRC / "afire/scripting/AfireInteropComponentFactory.generated.cpp"

ENGINE_COMPONENTS = ENGINE_ROOT / "include/afire/ecs/components"
ENGINE_ECS_HPP = ENGINE_ROOT / "include/afire/ecs/Ecs.hpp"

BINDINGS_OUT = SHARP_ROOT / "scripting/bindings/generated/Afire.Bindings"
BINDINGS_COVERAGE = SHARP_ROOT / "scripting/bindings/binding-coverage.json"
BINDINGS_MANIFEST = SHARP_ROOT / "scripting/bindings/afire-interop-bindings.json"
COMPONENT_SCRIPT_CATALOG = SHARP_ROOT / "scripting/bindings/component-script-catalog.json"
