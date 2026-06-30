Mô hình giám sát, cảnh báo chênh lệch nhiệt độ trong nhà- ngoài trời sử dụng STM32F103C8T6 và module SIM
- Phần cứng: STM32F103C8T6, module SIM A7680C, màn hình LCD16x2, cảm biến từ MC-31, còi báo, cảm biến DHT11
- Mô tả: Mô hình thực hiện chức năng giám sát nhiệt độ tại 2 địa điểm trong nhà và ngoài trời bằng 2 cảm biến DHT11. Nếu nhiệt độ chênh lệch giữa 2 cảm biến vượt quá ngưỡng nhiệt độ đã cài đặt, sẽ thực hiện gửi tin nhắn qua SMS tới điện thoại của người dùng.
Nếu có người mở của trong trường hợp này, còi báo sẽ kêu trong 10s rồi tắt, cảnh báo bảo vệ sức khoẻ cho người già và trẻ nhỏ, tránh nguy cơ sốc nhiệt khi di chuyển giữa 2 môi trường. Ngoài ra, người dùng cũng có thể bật/tắt quạt thông gió từ xa thông qua tin nhắn SMS.
