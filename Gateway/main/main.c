#include <main.h>

static const char *TAG = "[MAIN]";

static char search_server_name[20] = "";
static char list_server_name[2][20] = {"SERVER_1", "SERVER_2"};

static uint8_t connect_bt = false;
static uint8_t get_server = false;
static uint32_t temperature = 0;
static uint32_t temperature_var[2];

char REQUEST[512];
char SUBREQUEST[100];
char recv_buf[512];

esp_gattc_char_elem_t elem_result;
gattc_profile_inst_t profile;

static esp_ble_scan_params_t ble_scan_params = {
    .scan_type = BLE_SCAN_TYPE_ACTIVE,
    .own_addr_type = BLE_ADDR_TYPE_PUBLIC,
    .scan_filter_policy = BLE_SCAN_FILTER_ALLOW_ALL,
    .scan_interval = 0x50,
    .scan_window = 0x30,
    .scan_duplicate = BLE_SCAN_DUPLICATE_DISABLE,
};

static void gap_event_handler(esp_gap_ble_cb_event_t event, esp_ble_gap_cb_param_t *param)
{
    switch (event)
    {
    case ESP_GAP_BLE_SCAN_PARAM_SET_COMPLETE_EVT:
        esp_ble_gap_start_scanning(30);
        break;
    case ESP_GAP_BLE_SCAN_RESULT_EVT:
    {
        esp_ble_gap_cb_param_t *scan_result = (esp_ble_gap_cb_param_t *)param;
        if (scan_result->scan_rst.search_evt == ESP_GAP_SEARCH_INQ_RES_EVT)
        {
            uint8_t *adv_name = NULL;
            uint8_t adv_name_len = 0;
            adv_name = esp_ble_resolve_adv_data(scan_result->scan_rst.ble_adv,
                                                ESP_BLE_AD_TYPE_NAME_CMPL, &adv_name_len);
            esp_log_buffer_char(GATTC_TAG, adv_name, adv_name_len);
            if (adv_name != NULL)
            {
                if (strncmp((char *)adv_name, search_server_name, adv_name_len) == 0 && strlen(search_server_name) > 0)
                {
                    if (connect_bt == false)
                    {
                        connect_bt = true;
                        ESP_LOGI(TAG, "connect to the remote device: %s", search_server_name);
                        esp_ble_gap_stop_scanning();
                        esp_ble_gattc_open(profile.gattc_if, scan_result->scan_rst.bda, scan_result->scan_rst.ble_addr_type, true);
                    }
                }
            }
        }
        break;
    }
    default:
        break;
    }
}

static void gattc_event_handler(esp_gattc_cb_event_t event, esp_gatt_if_t gattc_if, esp_ble_gattc_cb_param_t *param)
{
    switch (event)
    {
    case ESP_GATTC_REG_EVT:
        profile.gattc_if = gattc_if;
        ESP_LOGI(GATTC_TAG, "REG_EVT");
        ESP_ERROR_CHECK(esp_ble_gap_set_scan_params(&ble_scan_params));
        break;
    case ESP_GATTC_CONNECT_EVT:
        ESP_LOGI(TAG, "ESP_GATTC_CONNECT_EVT conn_id %d, if %d", param->connect.conn_id, gattc_if);
        profile.conn_id = param->connect.conn_id;
        memcpy(profile.remote_bda, param->connect.remote_bda, sizeof(esp_bd_addr_t));
        ESP_LOGI(TAG, "Server address:");
        esp_log_buffer_hex(GATTC_TAG, profile.remote_bda, sizeof(esp_bd_addr_t));
        ESP_ERROR_CHECK(esp_ble_gattc_send_mtu_req(gattc_if, param->connect.conn_id));
        break;
    case ESP_GATTC_OPEN_EVT:
        if (param->open.status == ESP_GATT_OK)
            ESP_LOGI(GATTC_TAG, "Open success");
        break;
    case ESP_GATTC_DIS_SRVC_CMPL_EVT:
        if (param->dis_srvc_cmpl.status == ESP_GATT_OK)
        {
            esp_bt_uuid_t filter;
            filter.len = ESP_UUID_LEN_16;
            filter.uuid.uuid16 = SERVER_SERVICE_UUID;
            ESP_LOGI(TAG, "Discover service complete conn_id %d", param->dis_srvc_cmpl.conn_id);
            esp_ble_gattc_search_service(gattc_if, param->cfg_mtu.conn_id, &filter);
        }
        break;
    case ESP_GATTC_SEARCH_RES_EVT:
        if (param->search_res.srvc_id.uuid.len == ESP_UUID_LEN_16 && param->search_res.srvc_id.uuid.uuid.uuid16 == SERVER_SERVICE_UUID)
        {
            ESP_LOGI(TAG, "Service found, UUID16: %x", param->search_res.srvc_id.uuid.uuid.uuid16);
            get_server = true;
            profile.service_start_handle = param->search_res.start_handle;
            profile.service_end_handle = param->search_res.end_handle;
        }
        break;
    case ESP_GATTC_SEARCH_CMPL_EVT:
        if (get_server == false)
            break;
        uint16_t count = 0;
        profile.conn_id = param->search_cmpl.conn_id;
        ESP_ERROR_CHECK(esp_ble_gattc_get_attr_count(gattc_if,
                                                     param->search_cmpl.conn_id,
                                                     ESP_GATT_DB_CHARACTERISTIC,
                                                     profile.service_start_handle,
                                                     profile.service_end_handle,
                                                     INVALID_HANDLE,
                                                     &count));
        if (count > 0)
        {

            esp_bt_uuid_t filter;
            filter.len = ESP_UUID_LEN_16;
            filter.uuid.uuid16 = SERVER_CHAR_UUID;
            esp_ble_gattc_get_char_by_uuid(gattc_if,
                                           param->search_cmpl.conn_id,
                                           profile.service_start_handle,
                                           profile.service_end_handle,
                                           filter,
                                           &elem_result,
                                           &count);
            ESP_LOG_BUFFER_HEX(TAG, &elem_result, sizeof(esp_gattc_char_elem_t));
            esp_ble_gattc_read_char(profile.gattc_if, param->search_cmpl.conn_id, elem_result.char_handle, ESP_GATT_AUTH_REQ_NONE);
        }
        break;
    case ESP_GATTC_READ_CHAR_EVT:
        // ESP_LOGI(TAG, "Tested");
        // ESP_LOG_BUFFER_HEX(TAG, param->read.value, param->read.value_len);
        memcpy(&temperature, param->read.value, param->read.value_len);
        break;
    case ESP_GATTC_DISCONNECT_EVT:
        connect_bt = false;
        get_server = false;
        ESP_LOGI(TAG, "Test_disconnect");
        break;
    default:
        break;
    }
}

void receive_temp_task()
{
    uint8_t current_server = 0;
    memcpy(search_server_name, list_server_name[current_server], 20);
    TickType_t timeoutTick = xTaskGetTickCount();
    memset(temperature_var, 0, sizeof(temperature_var));
    while (1)
    {
        if (profile.gattc_if > 0 && elem_result.char_handle != 0 && get_server && connect_bt)
        {
            esp_ble_gattc_read_char(profile.gattc_if, profile.conn_id, elem_result.char_handle, ESP_GATT_AUTH_REQ_NONE);
        }
        if (get_server)
        {
            ESP_LOGI(TAG, "Server address: ");
            ESP_LOG_BUFFER_HEX(TAG, profile.remote_bda, ESP_BD_ADDR_LEN);
            ESP_LOGI(TAG, "%s: Temp is: %d*C", list_server_name[current_server], temperature);
            temperature_var[current_server] = temperature;
            current_server++;
            if (current_server >= sizeof(list_server_name) / sizeof(list_server_name[0]))
            {
                current_server = 0;
            }
            memcpy(search_server_name, list_server_name[current_server], 20);
            esp_ble_gap_disconnect(profile.remote_bda);
            esp_ble_gap_set_scan_params(&ble_scan_params);
            timeoutTick = xTaskGetTickCount();
        }
        if ((xTaskGetTickCount() - timeoutTick) > pdMS_TO_TICKS(10000))
        {
            current_server++;
            if (current_server >= sizeof(list_server_name) / sizeof(list_server_name[0]))
            {
                current_server = 0;
            }
            memcpy(search_server_name, list_server_name[current_server], 20);
            esp_ble_gap_set_scan_params(&ble_scan_params);
            timeoutTick = xTaskGetTickCount();
        }
            vTaskDelay(pdMS_TO_TICKS(1000));
        }
}

static void http_get_task(void *pvParameters)
{
    const struct addrinfo hints = {
        .ai_family = AF_INET,
        .ai_socktype = SOCK_STREAM,
    };
    struct addrinfo *res;
    struct in_addr *addr;
    int s, r;

    while (1)
    {
        int err = getaddrinfo(WEB_SERVER, WEB_PORT, &hints, &res);

        if (err != 0 || res == NULL)
        {
            ESP_LOGE(TAG, "DNS lookup failed err=%d res=%p", err, res);
            vTaskDelay(1000 / portTICK_PERIOD_MS);
            continue;
        }

        /* Code to print the resolved IP.

           Note: inet_ntoa is non-reentrant, look at ipaddr_ntoa_r for "real" code */
        addr = &((struct sockaddr_in *)res->ai_addr)->sin_addr;
        ESP_LOGI(TAG, "DNS lookup succeeded. IP=%s", inet_ntoa(*addr));

        s = socket(res->ai_family, res->ai_socktype, 0);
        if (s < 0)
        {
            ESP_LOGE(TAG, "... Failed to allocate socket.");
            freeaddrinfo(res);
            vTaskDelay(1000 / portTICK_PERIOD_MS);
            continue;
        }
        ESP_LOGI(TAG, "... allocated socket");

        if (connect(s, res->ai_addr, res->ai_addrlen) != 0)
        {
            ESP_LOGE(TAG, "... socket connect failed errno=%d", errno);
            close(s);
            freeaddrinfo(res);
            vTaskDelay(4000 / portTICK_PERIOD_MS);
            continue;
        }

        ESP_LOGI(TAG, "... connected");
        freeaddrinfo(res);
        sprintf(SUBREQUEST, "api_key=5KICRXSXRXL4OB8D&field1=%d&field2=%d", temperature_var[0], temperature_var[1]);
        sprintf(REQUEST, "POST /update HTTP/1.1\nHost:api.thingspeak.com\nConnection:close\nContent-type: application/x-www-form-urlencoded\nContent-length:%d\n\n%s\n", strlen(SUBREQUEST), SUBREQUEST);
        if (write(s, REQUEST, strlen(REQUEST)) < 0)
        {
            ESP_LOGE(TAG, "... socket send failed");
            close(s);
            vTaskDelay(4000 / portTICK_PERIOD_MS);
            continue;
        }
        ESP_LOGI(TAG, "... socket send success");

        struct timeval receiving_timeout;
        receiving_timeout.tv_sec = 5;
        receiving_timeout.tv_usec = 0;
        if (setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &receiving_timeout,
                       sizeof(receiving_timeout)) < 0)
        {
            ESP_LOGE(TAG, "... failed to set socket receiving timeout");
            close(s);
            vTaskDelay(4000 / portTICK_PERIOD_MS);
            continue;
        }
        ESP_LOGI(TAG, "... set socket receiving timeout success");

        /* Read HTTP response */
        do
        {
            bzero(recv_buf, sizeof(recv_buf));
            r = read(s, recv_buf, sizeof(recv_buf) - 1);
            for (int i = 0; i < r; i++)
            {
                putchar(recv_buf[i]);
            }
        } while (r > 0);

        ESP_LOGI(TAG, "... done reading from socket. Last read return=%d errno=%d.", r, errno);
        close(s);
        for (int countdown = 10; countdown >= 0; countdown--)
        {
            ESP_LOGI(TAG, "%d... ", countdown);
            vTaskDelay(1000 / portTICK_PERIOD_MS);
        }
        ESP_LOGI(TAG, "Starting again!");
    }
}

void app_main(void)
{
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND)
    {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);
    ESP_ERROR_CHECK(esp_bt_controller_mem_release(ESP_BT_MODE_CLASSIC_BT));
    esp_bt_controller_config_t bt_cfg = BT_CONTROLLER_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_bt_controller_init(&bt_cfg));
    ESP_ERROR_CHECK(esp_bt_controller_enable(ESP_BT_MODE_BLE));
    ESP_ERROR_CHECK(esp_bluedroid_init());
    ESP_ERROR_CHECK(esp_bluedroid_enable());
    ESP_ERROR_CHECK(esp_ble_gap_set_device_name(DEVICE_NAME));
    ESP_ERROR_CHECK(esp_ble_gattc_register_callback(gattc_event_handler));
    ESP_ERROR_CHECK(esp_ble_gap_register_callback(gap_event_handler));
    ESP_ERROR_CHECK(esp_ble_gattc_app_register(0));
    ESP_ERROR_CHECK(esp_ble_gatt_set_local_mtu(500));

    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    ESP_ERROR_CHECK(example_connect());

    xTaskCreate(receive_temp_task, "[receive_temp_task]", 4 * 1024, NULL, 5, NULL);
    xTaskCreate(&http_get_task, "http_get_task", 4 * 1024, NULL, 5, NULL);
}
