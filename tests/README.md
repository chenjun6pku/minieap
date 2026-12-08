# MiniEAP unit tests

These tests cover the GBK conversion helpers and the RJv3 service-field
formatting added for UTF-8 service names.

## Host compiler

```sh
gcc -std=gnu99 -Wall -Wextra -Wpedantic -DENABLE_GBCONV -Iinclude \
    tests/test_gbconv.c util/gbconv.c -o /tmp/test_gbconv
/tmp/test_gbconv

gcc -std=gnu99 -Wall -Wextra -Wpedantic -DENABLE_GBCONV \
    -ffunction-sections -fdata-sections \
    -Iinclude -Ipacket_plugin/rjv3 -Ipacket_plugin/rjv3/rjv3_hashes \
    tests/test_service_name.c \
    packet_plugin/rjv3/packet_plugin_rjv3_priv.c util/gbconv.c \
    -Wl,--gc-sections -o /tmp/test_service_name
/tmp/test_service_name
```

## OpenWrt SDK container

```sh
docker run --rm -v "$PWD:/src:ro" openwrt/sdk:x86_64-25.12.6 sh -c '
  cp -a /src /tmp/minieap-tests && cd /tmp/minieap-tests &&
  gcc -std=gnu99 -Wall -Wextra -DENABLE_GBCONV -Iinclude \
      tests/test_gbconv.c util/gbconv.c -o /tmp/test_gbconv &&
  /tmp/test_gbconv &&
  gcc -std=gnu99 -Wall -Wextra -DENABLE_GBCONV \
      -ffunction-sections -fdata-sections \
      -Iinclude -Ipacket_plugin/rjv3 -Ipacket_plugin/rjv3/rjv3_hashes \
      tests/test_service_name.c \
      packet_plugin/rjv3/packet_plugin_rjv3_priv.c util/gbconv.c \
      -Wl,--gc-sections -o /tmp/test_service_name &&
  /tmp/test_service_name'
```

The service-name test links a single translation unit from the plugin with
`-ffunction-sections`/`--gc-sections`, so only `rjv3_format_service_name()`
and its dependencies are retained.
