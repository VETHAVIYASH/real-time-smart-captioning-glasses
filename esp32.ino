#include <driver/i2s.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

#define OLED_MOSI 23
#define OLED_CLK 18
#define OLED_DC 21
#define OLED_CS 5
#define OLED_RESET 4

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &SPI, OLED_DC, OLED_RESET, OLED_CS);

// WIFI
const char* ssid = "";
const char* password = "";

// MQTT
const char* mqtt_server = "YOUR_MQTT_SERVER";

WiFiClient espClient;
PubSubClient client(espClient);

#define AUDIO_TOPIC "esp32/audio"
#define TEXT_TOPIC "esp32/text"

// I2S
#define I2S_SCK 33
#define I2S_WS 15
#define I2S_SD 35

#define SAMPLE_RATE 16000
#define BUFFER 1024

int16_t audioBuffer[BUFFER];

i2s_config_t i2s_config = {
  .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX),
  .sample_rate = SAMPLE_RATE,
  .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
  .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
  .communication_format = I2S_COMM_FORMAT_I2S,
  .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
  .dma_buf_count = 4,
  .dma_buf_len = BUFFER
};

i2s_pin_config_t pin_config = {
  .bck_io_num = I2S_SCK,
  .ws_io_num = I2S_WS,
  .data_out_num = I2S_PIN_NO_CHANGE,
  .data_in_num = I2S_SD
};

void mqttCallback(char* topic, byte* payload, unsigned int length)
{
  String message;

  for(int i=0;i<length;i++)
    message += (char)payload[i];

  Serial.println("Text: " + message);

  display.setTextSize(7);

  int textWidth = message.length() * 24; // width for size 4 text

  for(int x = SCREEN_WIDTH; x > -textWidth; x--)
  {
    display.clearDisplay();
    display.setCursor(x, 16);
    display.println(message);
    display.display();
    delay(20);
  }
}

void reconnect()
{
  while(!client.connected())
  {
    Serial.println("Connecting MQTT");

    if(client.connect("ESP32Client"))
    {
      client.subscribe(TEXT_TOPIC);
      Serial.println("MQTT connected");
    }
    else
    {
      delay(2000);
    }
  }
}

bool detectSound()
{
  int16_t buffer[256];
  size_t bytes_read;

  i2s_read(I2S_NUM_0, buffer, sizeof(buffer), &bytes_read, portMAX_DELAY);

  int32_t sum = 0;
  int samples_read = bytes_read / 2;
  if(samples_read == 0) return false;

  for(int i=0; i<samples_read; i++)
    sum += buffer[i];

  int16_t avg = sum / samples_read;

  int maxVal = 0;

  for(int i=0; i<samples_read; i++)
  {
    int v = abs(buffer[i] - avg);
    if(v > maxVal)
      maxVal = v;
  }

  return maxVal > 5000;
}

void recordAndSend()
{
  size_t bytes_read;

  display.clearDisplay();
  display.setCursor(0,0);
  display.setTextSize(5);
  display.println("REC...");
  display.display();

  for(int i=0;i<50;i++)
  {
    i2s_read(I2S_NUM_0,audioBuffer,sizeof(audioBuffer),&bytes_read,portMAX_DELAY);
    client.publish(AUDIO_TOPIC,(uint8_t*)audioBuffer,bytes_read);
  }

  client.publish(AUDIO_TOPIC,"END");

  Serial.println("Audio sent");
}

void setup()
{
  Serial.begin(115200);

  SPI.begin(OLED_CLK,-1,OLED_MOSI,OLED_CS);

  display.begin(SSD1306_SWITCHCAPVCC,0x3C);
  display.setTextColor(SSD1306_WHITE);

  display.clearDisplay();
  display.setCursor(0,0);
  display.println("Starting");
  display.display();

  WiFi.begin(ssid,password);

  while(WiFi.status()!=WL_CONNECTED)
  {
    delay(500);
    Serial.print(".");
  }

  Serial.println("WiFi connected");

  client.setBufferSize(2560);
  client.setServer(mqtt_server, 1885);
  client.setCallback(mqttCallback);

  i2s_driver_install(I2S_NUM_0,&i2s_config,0,NULL);
  i2s_set_pin(I2S_NUM_0,&pin_config);

  display.clearDisplay();
  display.setTextSize(6);
  display.setCursor(0,20);
  display.println("READY");
  display.display();
}

void loop()
{
  if(!client.connected())
    reconnect();

  client.loop();

  if(detectSound())
  {
    recordAndSend();
    delay(3000);
  }
}