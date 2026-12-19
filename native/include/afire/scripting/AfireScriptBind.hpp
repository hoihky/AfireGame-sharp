#pragma once

/**
 * Mark the next member for automatic <c>afire_*</c> interop + C# mirror codegen.
 *
 * @param suffix Interop name after <c>afire_&lt;componentPrefix&gt;_</c> (e.g. <c>get_enabled</c>).
 *
 * Example:
 * @code
 * AFIRE_SCRIPT_BIND(get_enabled)
 * [[nodiscard]] bool IsEnabled() const noexcept;
 *
 * AFIRE_SCRIPT_BIND(set_enabled)
 * void SetEnabled(bool value) noexcept;
 * @endcode
 *
 * Regenerate: ./tools/generate-csharp-bindings.sh (runs afire_script_bindgen.py).
 */
#define AFIRE_SCRIPT_BIND(suffix) /* afire_script_bind:suffix */
