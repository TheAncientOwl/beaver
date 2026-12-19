add_subdirectory(Logs)

# --- 1. Interface ---
add_library(beaver_sentinel_plugins_interface INTERFACE)
target_link_libraries(beaver_sentinel_plugins_interface INTERFACE
    beaver_sentinel_plugin__logs_interface
)

# --- 2. Implementation
add_library(beaver_sentinel_plugins INTERFACE)
target_link_libraries(beaver_sentinel_plugins INTERFACE
    beaver_sentinel_plugin__logs
)
