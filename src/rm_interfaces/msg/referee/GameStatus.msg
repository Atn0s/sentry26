# msg for referee system
# game status

# ==================== 常量定义（用于 game_type 字段）====================
# Game Type Constants
uint8 RMUC = 1      # RoboMaster 机甲大师赛
uint8 RMUT = 2      # RoboMaster 机甲大师单项赛
uint8 RMUA = 3      # ICRA RoboMaster 人工智能挑战赛
uint8 RMUL3V3 = 4   # RoboMaster 联盟赛 3V3
uint8 RMUL1V1 = 5   # RoboMaster 联盟赛 1V1

# ==================== 常量定义（用于 game_progress 字段）====================
# Game Progress Constants
uint8 GAME_UNSTARTED = 0         # 未开始比赛
uint8 GAME_READY = 1             # 准备阶段
uint8 GAME_INITIAL = 2           # 自检阶段
uint8 GAME_START_COUNTDOWN = 3   # 5s 倒计时
uint8 GAME_RUNNING = 4           # 对战中
uint8 GAME_STOP = 5              # 比赛结算中

# ==================== 消息字段 ====================
std_msgs/Header header           # 消息头（时间戳和坐标系）
uint8 game_type                  # 比赛类型（使用上面的常量）
uint8 game_progress              # 比赛阶段（使用上面的常量）
uint16 stage_remain_time         # 当前阶段剩余时间 (秒)
uint64 sync_time_stamp           # Unix 时间戳（需要 NTP 服务器）