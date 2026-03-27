#include "protocol_rs_v2.h"
#include "crc.h"
#include <stdlib.h>
#include <string.h>

// ==================== 构造函数 ====================
ProtocolRS::ProtocolRS(const char *port_name)
    : Uart(port_name), robot_interaction_data_recv_(nullptr)
{
    if (fd != -1)
    {
        rs_thread_handle_ = std::thread(&ProtocolRS::rs_thread, this);
        printf("ProtocolRS thread started (thread-safe version).\n");
    }
}

// ==================== 析构函数 ====================
ProtocolRS::~ProtocolRS()
{
    if (rs_thread_handle_.joinable())
    {
        rs_thread_handle_.join();
    }
    if (robot_interaction_data_recv_)
    {
        free(robot_interaction_data_recv_);
    }
}

// ==================== 发送数据（线程安全）====================
int ProtocolRS::rs_send(const uint16_t cmd_id, const uint8_t *data, const uint16_t len)
{
    std::lock_guard<std::mutex> lock(send_mutex_); // 🔒 保护发送缓冲区

    send_header_.sof = SOF;
    send_header_.data_length = len;
    send_header_.seq = 0;
    send_header_.crc8 = 0;

    memset(send_buf_, 0, sizeof(send_buf_));

    Append_CRC8_Check_Sum((uint8_t *)&send_header_, 5);
    memcpy(send_buf_, &send_header_, 5);
    memcpy(send_buf_ + 5, &cmd_id, 2);
    memcpy(send_buf_ + 7, data, len);
    Append_CRC16_Check_Sum(send_buf_, len + 9);

    uart_write((const char *)send_buf_, len + 9);

    // 调试输出（可选）
    for (int i = 0; i < len + 9; ++i) {
      printf("%x ", send_buf_[i]);
    }
    printf("\n");

    return 0;
}

// ==================== 发送交互数据 ====================
int ProtocolRS::rs_send_interaction(
    uint16_t data_cmd_id, uint16_t sender_id, uint16_t receiver_id,
    const uint8_t *user_data, const uint16_t len)
{
    robot_interaction_data_t *interaction_data =
        (robot_interaction_data_t *)malloc(len + 6);

    interaction_data->data_cmd_id = data_cmd_id;
    interaction_data->sender_id = sender_id;
    interaction_data->receiver_id = receiver_id;
    memcpy(interaction_data->user_data, user_data, len);

    rs_send(ROBOT_INTERACTION_DATA_ID, (uint8_t *)interaction_data, len + 6);

    free(interaction_data);
    return 0;
}

// ==================== 解析交互数据 ====================
int ProtocolRS::rs_read_interaction(const robot_interaction_data_t *robot_interaction_data)
{
    switch (robot_interaction_data->data_cmd_id)
    {
    case INTERACTION_LAYER_DELETE_ID:
        memcpy(&interaction_layer_delete_, robot_interaction_data->user_data,
               sizeof(interaction_layer_delete_t));
        break;

    case INTERACTION_FIGURE_ID:
        memcpy(&interaction_figure_, robot_interaction_data->user_data,
               sizeof(interaction_figure_t));
        break;

    case INTERACTION_FIGURE_2_ID:
        memcpy(&interaction_figure_2_, robot_interaction_data->user_data,
               sizeof(interaction_figure_2_t));
        break;

    case INTERACTION_FIGURE_3_ID:
        memcpy(&interaction_figure_3_, robot_interaction_data->user_data,
               sizeof(interaction_figure_3_t));
        break;

    case INTERACTION_FIGURE_4_ID:
        memcpy(&interaction_figure_4_, robot_interaction_data->user_data,
               sizeof(interaction_figure_4_t));
        break;

    case EXT_CLIENT_CUSTOM_CHARACTER_ID:
        memcpy(&ext_client_custom_character_, robot_interaction_data->user_data,
               sizeof(ext_client_custom_character_t));
        break;

    case SENTRY_CMD_ID:
        memcpy(&sentry_cmd_, robot_interaction_data->user_data, sizeof(sentry_cmd_t));
        break;

    case RADAR_CMD_ID:
        memcpy(&radar_cmd_, robot_interaction_data->user_data, sizeof(radar_cmd_t));
        break;

    default:
        break;
    }
    return 0;
}

// ==================== 接收数据状态机（线程安全）====================
int ProtocolRS::rs_read(const uint8_t data)
{
    // 调试输出（可选）
    // printf("recv: %2x ", data);

    if (recv_index_ == 0)
    {
        if (data == SOF)
        {
            recv_buf_[recv_index_++] = data;
        }
    }
    else if (recv_index_ == 5)
    {
        if (Verify_CRC8_Check_Sum((uint8_t *)recv_buf_, 5))
        {
            memcpy(&recv_header_, recv_buf_, 5);
            // printf("recv header: sof=%2x, len=%d, seq=%d\n", recv_header_.sof, recv_header_.data_length, recv_header_.seq);
            recv_buf_[recv_index_++] = data;
        }
        else
        {
            recv_index_ = 0;
            if (data == SOF)
            {
                recv_buf_[recv_index_++] = data;
            }
        }
    }
    else if (recv_index_ == recv_header_.data_length + 9u)
    {
        if (Verify_CRC16_Check_Sum((uint8_t *)recv_buf_, recv_header_.data_length + 9))
        {
            uint16_t cmd_id;
            memcpy(&cmd_id, recv_buf_ + 5, 2);
            // printf("cmd_id: %2x\n",cmd_id);
            // 🔒 加锁保护数据写入
            {
                std::lock_guard<std::mutex> lock(data_mutex_);

                switch (cmd_id)
                {
                case GAME_STATUS_ID:
                    memcpy(&game_status_, recv_buf_ + 7, recv_header_.data_length);
                    break;
                case GAME_RESULT_ID:
                    memcpy(&game_result_, recv_buf_ + 7, recv_header_.data_length);
                    break;
                case GAME_ROBOT_HP_ID:
                    memcpy(&game_robot_HP_, recv_buf_ + 7, recv_header_.data_length);
                    break;
                case EVENT_DATA_ID:
                    memcpy(&event_data_, recv_buf_ + 7, recv_header_.data_length);
                    break;
                case EXT_SUPPLY_PROJECTILE_ACTION_ID:
                    memcpy(&ext_supply_projectile_action_, recv_buf_ + 7, recv_header_.data_length);
                    break;
                case REFEREE_WARNING_ID:
                    memcpy(&referee_warning_, recv_buf_ + 7, recv_header_.data_length);
                    break;
                case DART_INFO_ID:
                    memcpy(&dart_info_, recv_buf_ + 7, recv_header_.data_length);
                    break;
                case ROBOT_STATUS_ID:
                    memcpy(&robot_status_, recv_buf_ + 7, recv_header_.data_length);
                    break;
                case POWER_HEAT_DATA_ID:
                    memcpy(&power_heat_data_, recv_buf_ + 7, recv_header_.data_length);
                    break;
                case ROBOT_POS_ID:
                    memcpy(&robot_pos_, recv_buf_ + 7, recv_header_.data_length);
                    break;
                case BUFF_ID:
                    memcpy(&buff_, recv_buf_ + 7, recv_header_.data_length);
                    break;
                case AIR_SUPPORT_DATA_ID:
                    memcpy(&air_support_data_, recv_buf_ + 7, recv_header_.data_length);
                    break;
                case HURT_DATA_ID:
                    memcpy(&hurt_data_, recv_buf_ + 7, recv_header_.data_length);
                    break;
                case SHOOT_DATA_ID:
                    memcpy(&shoot_data_, recv_buf_ + 7, recv_header_.data_length);
                    break;
                case PROJECTILE_ALLOWANCE_ID:
                    memcpy(&projectile_allowance_, recv_buf_ + 7, recv_header_.data_length);
                    break;
                case RFID_STATUS_ID:
                    memcpy(&rfid_status_, recv_buf_ + 7, recv_header_.data_length);
                    break;
                case DART_CLIENT_CMD_ID:
                    memcpy(&dart_client_cmd_, recv_buf_ + 7, recv_header_.data_length);
                    break;
                case GROUND_ROBOT_POSITION_ID:
                    memcpy(&ground_robot_position_, recv_buf_ + 7, recv_header_.data_length);
                    break;
                case RADAR_MARK_DATA_ID:
                    memcpy(&radar_mark_data_, recv_buf_ + 7, recv_header_.data_length);
                    break;
                case SENTRY_INFO_ID:
                    memcpy(&sentry_info_, recv_buf_ + 7, recv_header_.data_length);
                    break;
                case RADAR_INFO_ID:
                    memcpy(&radar_info_, recv_buf_ + 7, recv_header_.data_length);
                    break;
                case ROBOT_INTERACTION_DATA_ID:
                    if (robot_interaction_data_recv_)
                    {
                        free(robot_interaction_data_recv_);
                        robot_interaction_data_recv_ = nullptr;
                    }
                    robot_interaction_data_recv_ =
                        (robot_interaction_data_t *)malloc(recv_header_.data_length);
                    memcpy(robot_interaction_data_recv_, recv_buf_ + 7, recv_header_.data_length);
                    rs_read_interaction(robot_interaction_data_recv_);
                    break;
                case MAP_COMMAND_ID:
                    memcpy(&map_command_, recv_buf_ + 7, recv_header_.data_length);
                    break;
                case MAP_ROBOT_DATA_ID:
                    memcpy(&map_robot_data_, recv_buf_ + 7, recv_header_.data_length);
                    break;
                case MAP_DATA_ID:
                    memcpy(&map_data_, recv_buf_ + 7, recv_header_.data_length);
                    break;
                case CUSTOM_INFO_ID:
                    memcpy(&custom_info_, recv_buf_ + 7, recv_header_.data_length);
                    break;
                case CUSTOM_ROBOT_DATA_ID:
                    memcpy(&custom_robot_data_, recv_buf_ + 7, recv_header_.data_length);
                    break;
                case REMOTE_CONTROL_ID:
                    memcpy(&remote_control_, recv_buf_ + 7, recv_header_.data_length);
                    break;
                case CUSTOM_CLIENT_DATA_ID:
                    memcpy(&custom_client_data_, recv_buf_ + 7, recv_header_.data_length);
                    break;
                case MSG_IMU_INFO_ID:
                    memcpy(&msg_imu_info_, recv_buf_ + 7, recv_header_.data_length);
                    break;
                case MSG_MOVE_CMD_ID:
                    memcpy(&msg_move_cmd_, recv_buf_ + 7, recv_header_.data_length);
                    break;
                default:
                    break;
                }
            } // 🔓 自动解锁

            recv_index_ = 0;
            memset(recv_buf_, 0, sizeof(recv_buf_));
            memset(&recv_header_, 0, sizeof(recv_header_));

            if (data == SOF)
            {
                recv_buf_[recv_index_++] = data;
            }

            return 1;
        }
        else
        {
            recv_index_ = 0;
            if (data == SOF)
            {
                recv_buf_[recv_index_++] = data;
            }
        }
    }
    else
    {
        recv_buf_[recv_index_++] = data;
    }

    if (recv_index_ == 256)
    {
        recv_index_ = 0;
    }

    return 0;
}

// ==================== 接收线程 ====================
void *ProtocolRS::rs_thread()
{
    while (1)
    {
        uint8_t data;
        uart_read((char *)&data, 1);
        rs_read(data);
    }
}

// ==================== 便捷接口实现 ====================

void ProtocolRS::getGameStatus(game_status_t &output)
{
    std::lock_guard<std::mutex> lock(data_mutex_);
    output = game_status_;
}

void ProtocolRS::getGameRobotHP(game_robot_HP_t &output)
{
    std::lock_guard<std::mutex> lock(data_mutex_);
    output = game_robot_HP_;
}

void ProtocolRS::getRobotStatus(robot_status_t &output)
{
    std::lock_guard<std::mutex> lock(data_mutex_);
    output = robot_status_;
}

void ProtocolRS::getPowerHeatData(power_heat_data_t &output)
{
    std::lock_guard<std::mutex> lock(data_mutex_);
    output = power_heat_data_;
}

void ProtocolRS::getProjectileAllowance(projectile_allowance_t &output)
{
    std::lock_guard<std::mutex> lock(data_mutex_);
    output = projectile_allowance_;
}

void ProtocolRS::getRobotPos(robot_pos_t &output)
{
    std::lock_guard<std::mutex> lock(data_mutex_);
    output = robot_pos_;
}

void ProtocolRS::getHurtData(hurt_data_t &output)
{
    std::lock_guard<std::mutex> lock(data_mutex_);
    output = hurt_data_;
}

void ProtocolRS::getShootData(shoot_data_t &output)
{
    std::lock_guard<std::mutex> lock(data_mutex_);
    output = shoot_data_;
}

void ProtocolRS::getEventData(event_data_t &output)
{
    std::lock_guard<std::mutex> lock(data_mutex_);
    output = event_data_;
}
