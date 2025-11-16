#include <Arduino.h>
#include <regex.h>
#include <string.h>

int parse_regex(const char *inString, size_t inStringLen, char *outString, size_t *outStringLen) {
    regex_t regex;
    regmatch_t match[2];
    const char *pattern = "\\$\\(([0-9a-fA-F]{8})\\)";
    if (regcomp(&regex, pattern, REG_EXTENDED) != 0) {
        return -1;
    }
    const char *cursor = inString;
    char buffer[512] = {0};
    int count = 0;
    while (regexec(&regex, cursor, 2, match, 0) == 0) {
        if (match[0].rm_so < 0 || match[0].rm_eo < 0) break;
        strncat(buffer, cursor, match[0].rm_so);
        char hexStr[9] = {0};
        strncpy(hexStr, cursor + match[1].rm_so, 8);
        hexStr[8] = '\0';
        unsigned int val;
        sscanf(hexStr, "%x", &val);
        unsigned int group1 = (val >> 16) & 0xFFFF; 
        unsigned int group2 = (val >> 8) & 0xFF;      
        unsigned int group3 = val & 0xFF;            
        char replaceStr[64];
        snprintf(replaceStr, sizeof(replaceStr), "%u %u %u", group1, group2, group3);
        strcat(buffer, replaceStr);
        count += 3;  
        cursor += match[0].rm_eo;
        if (cursor >= inString + inStringLen) break;
    }
    strcat(buffer, cursor); 
    strncpy(outString, buffer, *outStringLen);
    outString[*outStringLen - 1] = '\0';
    *outStringLen = strlen(outString);
    regfree(&regex);
    return count;  
}

void setup() {
    Serial.begin(115200);
    delay(1000);
    Serial.println("ESP32 готов!");
}

void loop() {
    static char input[512] = {0};
    static char output[512 * 2] = {0};
    if (Serial.available()) {
        size_t len = Serial.readBytesUntil('\n', input, sizeof(input) - 1);
        input[len] = '\0';
        if (len > 0 && input[len-1] == '\r') {
            input[len-1] = '\0';
            len--;
        }
        size_t outLen = sizeof(output);
        unsigned long start = micros();
        int count = parse_regex(input, len, output, &outLen);
        unsigned long elapsed = micros() - start;
        Serial.println("Получено: ");
        Serial.println(input);
        Serial.println();
        Serial.println("=== РЕЗУЛЬТАТ ===");
        Serial.print("Выходная строка: ");
        Serial.println(output);
        Serial.print("Количество преобразований: ");
        Serial.println(count);
        Serial.print("Время выполнения (мкс): ");
        Serial.println(elapsed);
        Serial.println("==================\n");
        memset(input, 0, sizeof(input));
        memset(output, 0, sizeof(output));
    }
}