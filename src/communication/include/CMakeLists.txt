# 添加源文件
file(GLOB_RECURSE COMMON_LIST
    "*.h"
    "*.cpp"
)

# 排除旧版本的 protocol_rs.cpp，使用 v2 版本
list(FILTER COMMON_LIST EXCLUDE REGEX ".*protocol_rs\\.cpp$")

# 创建库
add_library(common SHARED ${COMMON_LIST})

# 安装库
install(TARGETS common
        LIBRARY DESTINATION lib
        ARCHIVE DESTINATION lib)