# Debugging, Tracing, Profiling
- Debugging: 
    + tìm lỗi và fix
    + cho phép dừng và tiếp tục chạy chương trình
- Tracing:
    + theo dõi luồng hoạt động của chương trình để hiểu vấn đề
    + thực hiện bằng cách thêm các code vào compile time hoặc run time
- Profiling:
    + phân tích tại run time để tối ưu hiệu năng
    + đạt được bằng cách lấy data từ chương trình, sau đó phân tích và chỉnh sửa

# Linux application stack
## User/kernel mode
- liên quan tới đặc quyền xử lý chương trình
- kernel có toàn quyền điều khiển
- user space chỉ có thể control cơ bản dưới dám sát của kernel
## Processes and Threads
- process: 1 nhóm các tài nguyên mà kernel cho phép chương trình xử dụng (ram, cpu, ...)
    + được chỉ định bởi PID
    + thông tin process nằm ở `/proc/<pid>`
    + 1 process khi start thì ban đầu nó khởi tạo 1 thread được biểu diễn bởi struct `task_struct` và có thể lập lịch
    + trong kernel, 1 process được biểu thị bằng 1 thread gắn với nhiều tài nguyên
    + process mới có thể tạo bằng `fork()`
- thread: 
    + đơn vị xử lý độc lập, chia sẻ tài nguyên trong 1 process
    + có cùng không gian địa chỉ ảo, bảng file table, ...
    + thread mới có thể được tạo bằng `pthread_create()`
    + mỗi thời điểm chỉ có 1 task được thực hiện

## MMU and memory management
- MMU cho phép truy cập giới hạn vào page mapping
- page size cố định theo kiến trúc
- mỗi process có vùng bộ nhớ ảo của nó (biến `mm` trong struct `task_struct`)
- ASLR (Address Space Layout Randomization): cơ chế random bố cục không gian địa chỉ ở tầng user space
- các process có các vùng bộ nhớ khác nhau
    + ![alt text](images/image.png)
- Kernel memory map
    + kernel có vùng memory mapping của nó
    + ![alt text](images/image-1.png)
    + Kernel Address Space Layout Randomization (KASLR) cũng cho phép ngẫu nhiên hóa bố cục không gian địa chỉ của kernel (tương tự ASLR ở userspace nhưng áp dụng cho nhân hệ điều hành để chống khai thác lỗ hổng).
- Userspace memory segments
    + khi start 1 process, kernel sẽ thiết lập 1 số Virtual Memory Areas (VMA) bới struct `vm_area_struct`
    + VMA là vùng nhớ được map với các thuộc tính (R/W/X)
    + Lỗi segmentation fault là khi chương trình truy cập vùng unmapped hoặc 1 vùng mapped không có quyền truy cập (ví dụ write vào dùng read-only)
    + vùng memory mới có thể được tạo bằng `mmap()`
    + các ánh xạ bộ nhớ của các app được đặt ở `/proc/<pid>/maps`
- Virtual memory và physical memory
    + 1 vùng nhớ có thể được chia sẻ giữa nhiều process
    + các vùng nhớ không liền kề có thể được ảo hóa thành liền kề nhau
    + ![alt text](images/image-2.png)
- Userspace memory types:
    + bộ nhớ của ứng dụng được chia thành 4 loại
    + ![alt text](images/image-3.png)
    + Anonymous: vùng nhớ từ RAM
    + File-backed: vùng nhớ từ file
- Map memory theo nhu cầu
    + không gian bộ nhớ ảo được cấp phát khi có yêu cầu, nhưng chưa map vào vùng nhớ vật lý ngay
    + khi CPU truy cập vào vùng nhớ chưa được map vật lý đó, sẽ có lỗi page fault và kernel sẽ cấp phát bộ nhớ vật lý cho ứng dụng
    + virtual memory được map toàn bộ vào physical memory chỉ khi cần để tăng tốc khởi động, tránh dùng các vùng bộ nhớ lãng phí
    + Lazy allocation:  
        - CPU truy cập vào địa chỉ ảo, nhưng chưa được map vào vùng vật lý
        - MMU tìm địa chỉ ảo đó chưa được mapping trong bảng Page table -> báo Page fault về CPU
        - CPU ngay lập tức thực hiện việc map địa chỉ vật lý:
            + nếu virtual address là valid thì tìm page vật lý để map, tạo bảng entry cho MMU
        - MMU sẽ tìm được địa chỉ vật lý map với virtual address đó
- Các chỉ số đo lường memory
    + VSS/VSZ: virtual set size - kích thước bộ nhớ ảo, bao gồm cả vùng bộ nhớ ảo và các shared libraries
    + RSS: Resident set size - RAM vật lý thực thế mà process đang giữ
    + PSS: Proportional set size - dung lượng RAM thực tế tính theo tỷ lệ chia sẻ
    + USS: Unique set size dung lượng RAM vật lý dành riêng cho process đó, process bị tắt thì vùng này sẽ mất
    + tính theo kích thước: VSS >= RSS >= PSS >= USS

## The process context
- có thể hiểu là toàn bộ dữ liệu trong thanh ghi của CPU gắn với process đó
- trong process context thì có thể bị sleep hoặc bị ngắt

## Scheduling
- bộ lập lịch có thể được kích hoạt bằng nhiều cách.
- Khi thực thi hàm lập lịch, bộ lập lịch sẽ chọn 1 process mới để chạy và gọi `switch_to()`
- `switch_to()` được định nghĩa theo từng kiến trúc cpu và nó lưu ngữ cảnh của process hiện tại và khôi phục task tiếp theo và đưa task tiếp theo vào running
- Linux kernel schedule:
    + quyết định task nào được chạy
    + quyết định task đó chạy ở CPU nào
    + lập lịch cho task ở userspace và kernel space
    + mỗi task được gắn vào 1 scheduling class để class đó quyết định cách lập lịch cho task
- Non-realtime class - 3 loại: (dành cho những task không cần ưu tiên cao, chúng chia sẻ CPU để thực thi task)
    + `SCHED_OTHER`: loại mặc định, dùng thuật toán time-sharing, còn gọi là `SCHED_NORMAL`
    + `SCHED_BATCH`: tương tự `SCHED_OTHER` nhưng dùng cho tác vụ tốn tài nguyên CPU mà có ảnh hưởng tới thời gian wakeup
    + `SCHED_IDLE`: lớp ưu tiên thấp, chạy khi không còn cái nào ưu tiên hơn
    > `SCHED_OTHER` và `SCHED_BATCH` dùng giá trị `nice value` của Linux để tăng/giảm tần số lập lịch, giá trị càng cao thì task ít được lập lịch thường xuyên hơn
- Realtime class - 3 loại: (dành cho những task cần phản hồi tức thì, cần phải ưu tiên ngay)
    + `SCHED_FIFO`: lập lịch cho các task hoạt động theo FIFO, có thể gán mức ưu tiên từ 1 - 99
    + `SCHED_RR`: tương tự `SCHED_FIFO` nhưng luân phiên giữa các task cùng độ ưu tiên, có thể gán mức ưu tiên từ 1 - 99
    + `SCHED_DEADLINE`: dành cho task thực hiện công việc lặp đi lặp lại
    > Việc dùng các class này chưa đủ để đạt được realtime
- Changing the scheduling class:
    + mặc định scheduling class gán vào mỗi task là `SCHED_OTHER`
    + có thể đổi class bằng `sched_setscheduler` hoặc tool `chrt`
    + 1 số lệnh với `chrt`
        - `chrt -f/-b/-o/-r/-d -p PRIO PID`: đổi class của task đang chạy
        - `chrt -f/-b/-o/-r/-d PRIO CMD`: chạy 1 chương trình mới
        - `chrt -p PID`: show class và priority của 1 task

## Execution mode switching
- Execution mode switching là việc thay đổi mode thực thi của bộ xử lý (kernel <-> user)
    + thay đổi chủ động: khi có lệnh được kernel/user gọi tới user/kernel, ví dụ user gọi open file thì mode sẽ chuyển từ user sang kernel
    + thay đổi bị động: khi nhận các exception (MMU fault, interrupt, ...)
- Khi chuyển từ user sang kernel, CPU buộc phải đi vào 1 kernel entrypoint để thực thi các đoạn code cấu hình chính xác state cho việc xử lý ở kernel mode
- Kernel đảm bảo việc lưu các thanh ghi, chuyển đổi sang kernel stack. Kernel sẽ không dùng user stack vì lý do bảo mật

## Exceptions
- 2 loại:
    + exceptions bất đồng bộ: khi 1 lỗi xuất hiện trong khi đang xử lý hoặc khi nhận 1 ngắt
    + exceptions đồng bộ: khi xử lý 1 vài dòng lệnh đặc biệt (breakpoint, syscall, ...)

## Interrupts
- là tín hiệu bất đồng bộ được tạo ra bởi ngoại vi phần cứng
- khi nhận 1 ngắt, CPU sẽ đổi mode thực thi bằng cách nhảy tới 1 vector đặc biệt và chuyển qua kernel mode để xử lý ngắt
- khi CPU có nhiều core, ngắt thường chuyển tới 1 nhân duy nhất, điều này được gọi là IRQ affinity, nó cho phép điều khiển khối lượng IRQ trên mỗi CPU

## Interrupt context
- khi xử lý ngắt, kernel thực thi 1 context gọi là interrupt context
- context này không thể truy cập bằng userspace
- ![alt text](images/image-4.png)

## System calls
- cho phép userspace gửi yêu cầu tới kernel 
- kernel export các hàm syscall tới userspace qua thư viện `unistd.h`
- mỗi system call được gắn 1 số chỉ định, kernel sẽ kiểm tra số đó với bảng pointer tới các hàm 

## Kernel execution contexts
- kernel thực thi code trong nhiều context dựa vào sự kiện mà nó xử lý (ngắt, task, ...)
- kthreads - kernel threads: là 1 loại struct `task_struct` mà có `mm = NULL`, không có bất kỳ tài nguyên user nào được gắn vào
- mọi kernel thread này đều được clone từ process `kthreadd` và có thể được tạo bằng `kthread_create()`
- Kernel thread được lập lịch và cho phép sleep như các process trong process context
- kernel thread được đặt trong dấu `[name_kthread]` khi gõ lệnh `ps`
- ![alt text](images/image-5.png)

## Workqueues
- cho phép lập lịch các công việc mà sẽ được xử lý trong tương lai
- nó thực hiện các công việc trong kernel thread, cho phép sleep và ngắt có thể tới được khi đang xử lý

## Softirq
- xử lý các tác vụ sau khi ngắt phần cứng kết thúc, cần độ trễ thấp
- nó thực thi trong software interrupt context
- softirq sẽ thực hiện trong bottom-half và không được phép sleep

## Interrupts & Softirqs
- ![alt text](images/image-6.png)

## Threaded interrupts
- là cơ chế cho phép xử lý ngắt bằng cách dùng 1 hard IRQ handler và 1 threaded IRQ handler, tạo bằng cách `request_threaded_irq()`, nó chạy ở kthread riêng của từng IRQ
- 1 threaded IRQ cho phép thực thi các tác vụ có khả năng sleep trong trong kthread
- kthread được đặt tên là `irq/<irq>-<name>` trong lệnh `ps`

## Allocations and context
- cấp phát bộ nhớ trong kernel dùng `kmalloc` hoặc `kzalloc` với tham số `gfp_mask`
    + `GFP_KERNEL`: cấp phát thường, có thể sleep trong khi cấp phát, không thể dùng trong interrupt context
    + `GFP_ATOMIC`: cấp phát atomic, không được sleep trong khi cấp phát data

# Linux Common Analysis & Observability Tools
## Pseudo filesystems
- `procfs` - mount vào `/proc`: chứa thông tin về các process và thông tin hệ thống
    + `/proc/cpuinfo`: thông tin CPU
    + `/proc/meminfo`: thông tin memory
    + `/proc/sys`: tham số hệ thống để tùy chỉnh
    + `/proc/interrupts`: ngắt trên mỗi CPU, `/proc/irq` chứa thông tin mỗi đường ngắt
        - `/proc/<pid>/status`
        - `/proc/<pid>/maps`
        - `/proc/<pid>/fd`
        - `/proc/<pid>/task`
- `sysfs` - mount vào `/sys`: thông tin về phần cứng, device, quan hệ device và driver, các subsystem
    + `/sys/bus`: chứa thông tin device, drivers mỗi bus
    + `/sys/class`: chứa các device đã đăng kí bởi driver
    + `/sys/kernel`: chứa file để debug kernel
- `debugfs` - mount vào `/sys/kernel/debug`: `mount -t debugfs none /sys/kernel/debug`
    + là filesystem trên RAM chứa thông tin debug
    + các subsystems (`clk`, `block`, `dma`, `gpio`, ...) đẩy thông tin debug vào đây
    + `/sys/kernel/debug/dynamic_debug`: cho phép bật tắt log trong khi đang chạy mà không cần biên dịch lại
    + `/sys/kernel/debug/clk/clk_summary`: xem cấu trúc, trạng thái, tần số của các bộ clock

## ELF file analysis
- Executable and Linkable Format
- ![alt text](images/image-7.png)
- là file bắt đầu với header mà header đó chứa cấu trúc binary của file, các ví dụ của nó là `.o`, `.so`, `.dll`, `.ko`, ...
- nó là tập hợp các phần chứa dữ liệu:
    + `.text`: chứa code
    + `.data`: chứa data
    + `.rodata`: chứa read-only data
    + `.debug_info`: chứa thông tin debug
- các section là thành phần của 1 segment mà có thể được nạp vào bộ nhớ
- `binutils` for ELF analysis
    + là công cụ để thao tác với file binary, gồm lệnh `ld`, `as`, và các tool khác
    + `readelf`: hiển thị thông tin về ELF file
    + `objdump`: hiển thị thông tin và dịch ngược ELF file
    + `objcopy`: convert ELF file hoặc giải nén các phần của nó
    + `nm`: hiển thị danh sách ký hiệu được nhúng vào ELF file
    + `addr2line`: tìm dòng code từ 1 địa chỉ, sử dụng ELF file với thông tin debug
    + ví dụ:
        - ![alt text](images/image-8.png)
        - ![alt text](images/image-9.png)
    + `ldd`: hiển thị shared lib mà file ELF dùng, nó liệt kê tất cả thư viện được dùng tại thời điểm link
        - ![alt text](images/image-10.png)
## Monitoring tools
- linux có nhiều công cụ để theo dõi các thông tin hệ thống như: `ps`, `top`, `htop`, `free`, `vmstat`
- các tool này đều dựa vào thông tin trong `sysfs` và `procfs` filesystem để lấy thông tin và hiển thị dễ nhìn

## Processes and CPU monitoring tools
- `ps`
- `top`, `htop`
- `mpstat`: hữu ích khi muốn theo dõi sự phân bố không đều workload của CPU, ngắt IRQ chưa tối ưu

## Memory monitoring tools
- `free`: check bộ nhớ RAM
- `vmstat`: hiển thị thông tin về virtual memory usage, nó xem 1 kernel block là 1024 bytes
- `pmap`: hiển thị memory map mà process đó đang chiếm giữ 1 cách dễ nhìn hơn đọc từ `/proc/<pid>/maps`
    + `0047f000 28K r-x-- login.shadow`
    + start addr |   size | permissions   | tên ánh xạ của vùng nhớ

## I/O monitoring tools
- `iostat`: hiển thị thông tin về i/o trên mỗi device trong hê thống, có thể check được device đang quá tải lưu lượng i/o hay không
- `iotop`: theo dõi lưu lượng i/o real-time của từng process, thread đang chạy

## Networking observability tools
- `ss`: hiển thị status của network socket, nó thấy thông tin từ `/proc/net`
- `iftop`: hiển thị bandwidth usage
- `tcpdump`: liên quan về network traffic
- `wireshark`: tương tự `tcpdump` nhưng có GUI