idf_component_register(SRCS "device_status.cpp" "status_json.cpp" "status_csv.cpp" "configuration_view.cpp" "status_html.cpp" "read_route.cpp" "status_snapshot.cpp" "read_response.cpp" "read_session.cpp" "read_request.cpp" "request_frame.cpp" "mbedtls_reader.cpp" "fixture_tls_pin.cpp" "fixture_tls_handshake.cpp" "fixture_tls_context.cpp" "fixture_tls_bio.cpp" "fixture_tls_socket.cpp" "fixture_tls_loopback.cpp" "fixture_tls_plan.cpp" INCLUDE_DIRS "include"
    REQUIRES shelly_rpc energy_schedule mbedtls PRIV_REQUIRES lwip)
target_compile_features(${COMPONENT_LIB} PUBLIC cxx_std_17)
