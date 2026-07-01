# DRS-4 Analysis Data Baseline

![C++](https://img.shields.io/badge/C%2B%2B-ROOT-00599C?style=for-the-badge&logo=cplusplus&logoColor=white)
![DRS-4](https://img.shields.io/badge/DRS--4-Waveform%20Digitizer-0F766E?style=for-the-badge)
![PSD](https://img.shields.io/badge/PSD-Q--ratio-7C3AED?style=for-the-badge)
![Baseline](https://img.shields.io/badge/Baseline-Preprocessing-16A34A?style=for-the-badge)

Baseline C++/ROOT để đọc dữ liệu nhị phân từ thiết bị số hóa **DRS-4**, tiền xử lý xung, hiệu chỉnh time-walk bằng **ARC/zero-crossing**, lọc nhiễu bằng **moving average**, sau đó tính các đặc trưng PSD như `short_gate`, `long_gate`, `Q_ratio`, `Q_ratio_new`, `E` và `pulse_height`.

Repository này là tầng xử lý nền trước khi dữ liệu được xuất sang các pipeline học máy/CNN. Nó giữ lại đúng tinh thần baseline: đơn giản, trực tiếp, có thể kiểm tra từng bước trên ROOT.

## Vai trò trong pipeline nghiên cứu

```mermaid
flowchart LR
    A["DRS-4 binary .dat"] --> B["Đọc header, time calibration, waveform"]
    B --> C["Đảo dấu, đổi ADC sang Volt"]
    C --> D["Trừ pedestal"]
    D --> E["Moving average filter"]
    E --> F["ARC / zero-crossing alignment"]
    F --> G["PSD gates"]
    G --> H["ROOT TTree + waveform histograms"]
    H --> I["CSV / notebook / CNN pipeline"]
```

Trong project 2D-CNN phía sau, dữ liệu cần được đưa về cùng hệ quy chiếu thời gian và cùng dạng đặc trưng ổn định. Baseline này xử lý phần đó: đọc tín hiệu thô, làm sạch, căn chỉnh xung, tính Q-ratio và lưu kết quả dưới dạng ROOT.

## Cấu trúc thư mục

```text
.
├── README.md
├── Tiền xử lý dữ liệu.docx
└── DRS-4-AnalysisData/
    ├── read_binary_and_PSD_zero_crossing.cpp
    ├── Mapping.cpp
    ├── TTreeDeclaring.cpp
    ├── SettingPars.txt
    ├── REAME.txt
    ├── file code xuất dữ liệu root qua csv.txt
    ├── Analysis/
    │   └── PSDFunc.cpp
    ├── PreProc/
    │   ├── moving_average_filter.cpp
    │   └── zero_crossing_function.cpp
    ├── Data/
    │   └── README.md
    └── Output/
        └── README.md
```

> Các file `.dat`, `.root`, `.csv`, executable build và output nặng không được commit. Chúng được loại trừ bằng `.gitignore` để repo giữ vai trò source-code baseline.

## Tài liệu Word

File [Tiền xử lý dữ liệu.docx](Ti%E1%BB%81n%20x%E1%BB%AD%20l%C3%BD%20d%E1%BB%AF%20li%E1%BB%87u.docx) mô tả nền tảng xử lý dữ liệu đo từ thiết bị số hóa:

- Dữ liệu thô dạng ma trận 2 chiều, mỗi hàng là một sự kiện, mỗi cột là một bin thời gian.
- Nhu cầu xử lý time-walk khi trigger cố định làm các xung cùng bản chất bị lệch thời điểm.
- Phương pháp **ARC** để xác định thời điểm tới của bức xạ và căn chỉnh xung.
- Phương pháp **moving average** để giảm nhiễu ngẫu nhiên nhưng vẫn giữ đáp ứng bước tương đối sắc.

## Thành phần source chính

| File | Vai trò |
|---|---|
| `read_binary_and_PSD_zero_crossing.cpp` | Chương trình chính: đọc binary DRS-4, đọc `SettingPars.txt`, tạo ROOT output, chạy preprocess và analysis. |
| `SettingPars.txt` | File cấu hình: tên data input, tên output, số event, danh sách bước tiền xử lý, danh sách hàm phân tích, có lưu waveform hay không. |
| `Mapping.cpp` | Map mã cấu hình `A1`, `A2`, `B1` sang hàm xử lý cụ thể. |
| `PreProc/moving_average_filter.cpp` | Lọc trung bình trượt, hiện dùng cửa sổ 11 điểm để giảm nhiễu. |
| `PreProc/zero_crossing_function.cpp` | ARC + tìm zero crossing + dịch waveform để hiệu chỉnh time-walk. |
| `Analysis/PSDFunc.cpp` | Tính `short_gate`, `long_gate`, `Q_ratio`, `Q_ratio_new`, năng lượng và pulse height. |
| `TTreeDeclaring.cpp` | Khai báo ROOT `TTree` và các branch output. |
| `file code xuất dữ liệu root qua csv.txt` | Macro ROOT tham khảo để xuất waveform histogram từ `.root` sang `.csv`. |

## Cấu hình chạy

Ví dụ `SettingPars.txt`:

```text
#Begin
#DataFileName
run_Dalat_015.dat
#OutputFileName
rrun_Dalat_015_1.root
#Nevent
5
#PreProc
A1
A2
#Analyse
B1
#WaveformSave(YES/NO)
YES
#End
```

Ý nghĩa:

| Khóa | Ý nghĩa |
|---|---|
| `#DataFileName` | Tên file `.dat` đặt trong `DRS-4-AnalysisData/Data/`. |
| `#OutputFileName` | Tên file ROOT sinh ra trong `DRS-4-AnalysisData/Output/`. |
| `#Nevent` | Số event cần đọc. |
| `#PreProc` | Danh sách bước tiền xử lý. `A1` là moving average, `A2` là zero crossing. |
| `#Analyse` | Danh sách hàm phân tích. `B1` là PSD function. |
| `#WaveformSave(YES/NO)` | Nếu `YES`, lưu từng waveform histogram `h0`, `h1`, ... vào ROOT file. |

## Thuật toán tiền xử lý

### 1. Đọc binary DRS-4

Chương trình đọc format DRS-4 gồm:

- `FHEADER`: tag `DRS`, version.
- `THEADER`: time header.
- `BHEADER`: board serial number.
- `EHEADER`: event metadata.
- `TCHEADER`: trigger cell.
- `CHEADER`: channel header.
- `bin_width`: calibration thời gian cho từng channel.
- `voltage[1024]`: waveform ADC raw cho từng sự kiện.

ADC được đổi sang Volt theo công thức trong code:

```cpp
waveform[b][chn_index][i] = (voltage[i] / 65535. + eh.range / 1000.0 - 0.5);
waveform[b][chn_index][i] = waveform[b][chn_index][i] * (-1.);
```

### 2. Trừ pedestal

Pedestal được lấy trung bình trên vùng đầu xung:

```cpp
for (i = 10; i < 50; i++) pedestal += waveform[b][chn_index][i];
pedestal = pedestal / 40.;
```

Sau đó toàn bộ waveform được trừ pedestal để đưa baseline về gần 0.

### 3. Moving average filter

`moving_average_filter.cpp` dùng cửa sổ 11 điểm:

```cpp
int filterWidth = 11;
```

Đây là bộ lọc đơn giản nhưng hữu ích để giảm nhiễu ngẫu nhiên trước khi xác định điểm zero-crossing.

### 4. ARC và zero crossing

`zero_crossing_function.cpp` thực hiện ba bước:

1. Dịch waveform đi `bin_shift = 10`.
2. Tạo tín hiệu ARC:

```text
zero_crossing = shifted_waveform - attenuated_factor * waveform
```

với `attenuated_factor = 0.8`.

3. Tìm vùng đổi dấu và dịch waveform sao cho thời điểm tới được căn chỉnh ổn định hơn.

Mục tiêu là giảm ảnh hưởng time-walk: cùng một dạng xung nhưng biên độ khác nhau có thể vượt trigger tại thời điểm khác nhau nếu dùng ngưỡng cố định.

## Thuật toán PSD

`Analysis/PSDFunc.cpp` tính các đại lượng:

```text
long_gate  = sum waveform[1:300]
short_gate = sum waveform[70:300]
Q_ratio    = short_gate / long_gate
Q_ratio_new = (long_gate - prompt_gate) / long_gate
E = 71.744 * long_gate + 17.307
```

Trong đó:

| Đại lượng | Ý nghĩa |
|---|---|
| `long_gate` | Tích phân tổng trên cửa sổ dài. |
| `short_gate` | Tích phân phần đuôi xung. |
| `Q_ratio` | Chỉ số PSD truyền thống để phân biệt tail gamma/neutron. |
| `Q_ratio_new` | Biến thể Q-ratio dựa trên phần còn lại sau vùng prompt. |
| `E` | Quy đổi năng lượng tuyến tính từ `long_gate`, phụ thuộc calibration. |
| `pulse_height` | Đỉnh xung trong vùng long gate. |

## Cài đặt môi trường

Baseline này cần C++ compiler và CERN ROOT.

Trên Ubuntu/WSL:

```bash
sudo apt update
sudo apt install build-essential
```

Cài ROOT theo hướng dẫn chính thức của CERN ROOT cho môi trường của bạn. Sau khi cài, kiểm tra:

```bash
root-config --version
root -l
```

## Biên dịch

Di chuyển vào thư mục source:

```bash
cd DRS-4-AnalysisData
```

Biên dịch:

```bash
g++ -o read_binary_and_PSD_zero_crossing read_binary_and_PSD_zero_crossing.cpp `root-config --glibs --cflags`
```

## Chạy baseline

1. Đặt file `.dat` vào:

```text
DRS-4-AnalysisData/Data/
```

2. Sửa `SettingPars.txt` cho đúng tên input/output và số event.

3. Chạy:

```bash
./read_binary_and_PSD_zero_crossing
```

4. Mở output ROOT:

```bash
root -l
TBrowser b
```

File kết quả nằm trong:

```text
DRS-4-AnalysisData/Output/
```

## Output ROOT

Mỗi event được lưu vào `TTree` tên `T` với các branch:

| Branch | Mô tả |
|---|---|
| `short_gate` | Tích phân vùng tail. |
| `long_gate` | Tích phân toàn cửa sổ PSD. |
| `Q_ratio` | Tỷ số tail/long. |
| `E` | Năng lượng quy đổi từ long gate. |
| `Q_ratio_new` | Biến thể PSD ratio. |
| `pulse_height` | Biên độ đỉnh xung. |

Nếu `WaveformSaveDecision` là `YES`, chương trình cũng lưu histogram `h0`, `h1`, ... cho từng waveform.

## Xuất ROOT sang CSV

File `file code xuất dữ liệu root qua csv.txt` chứa macro tham khảo để xuất histogram waveform sang CSV:

```bash
root root_to_3excel_safe.cpp
```

Macro này duyệt các histogram `h0`, `h1`, ... trong ROOT file và ghi mỗi waveform thành một dòng CSV với 1024 bin.

## Ghi chú dữ liệu

Raw DRS-4 `.dat` có thể rất lớn, ví dụ hàng trăm MB đến hơn 1GB mỗi run. Vì vậy repo không lưu:

- `*.dat`
- `*.root`
- `*.csv`
- executable build
- output phân tích sinh ra

Muốn tái chạy, hãy đặt dữ liệu local vào `DRS-4-AnalysisData/Data/` theo đúng tên trong `SettingPars.txt`.

## Ghi chú kỹ thuật

- Code hiện chọn `chn_index = 0`, tức channel 1 sau mapping nội bộ.
- `Nevent` nên đặt nhỏ khi kiểm thử pipeline, sau đó tăng dần.
- Nếu output ROOT quá lớn, đặt `#WaveformSave(YES/NO)` thành `NO` để chỉ lưu `TTree`.
- Các hằng số gate và calibration trong `PSDFunc.cpp` là baseline ban đầu; khi đổi detector/run/calibration cần kiểm tra lại.
- `Output/run01.txt` đang được ghi như log waveform 400 bin đầu; thư mục `Output/` cần tồn tại trước khi chạy.

## Liên hệ với pipeline 2D-CNN

Baseline này cung cấp tầng xử lý vật lý/tín hiệu trước khi dữ liệu được đưa sang pipeline học sâu:

```text
DRS-4 binary -> ROOT/PSD baseline -> CSV/Numpy -> preprocessing notebook -> CWT -> 2D-CNN
```

Nói ngắn gọn: repo này là "xương sống" để đưa dữ liệu đo thực nghiệm từ thiết bị DRS-4 về dạng có thể phân tích bằng PSD truyền thống và làm đầu vào cho các mô hình học máy sau đó.
