import json
import os
import subprocess as sp
import wave
from pathlib import Path
import numpy as np
from scipy import signal
from scipy.io.wavfile import read as wav_read, write as wav_write
from piper import PiperVoice, SynthesisConfig

ROOT = Path(__file__).resolve().parents[1] / "Goc-Pho-Ky-La"
VOICES_DIR = ROOT / "voices"
MODEL_PATH = VOICES_DIR / "minhquang.onnx"
CONFIG_PATH = VOICES_DIR / "config.json"
R = 48000
pi = np.pi

EPISODES = [
    {
        "ep": "EP016", "seed": 20276, "key_shift": 0, "sfx_mode": "vending_milk",
        "title_yt": "Ở góc phố này, máy bán hàng hỏng điện 5 năm rồi nhưng ấn nút nào cũng rơi ra sữa nóng... 🥛✨",
        "title_vi": "Ở góc phố này, máy bán hàng hỏng điện 5 năm rồi nhưng ấn nút nào cũng rơi ra sữa nóng",
        "sched_hint": "2027-01-08T12:30:00Z (19:30 VN ngày 08/01/2027)",
        "tags": "Góc Phố Kỳ Lạ,Ở góc phố này,máy bán hàng tự động,sữa nóng,hoạt hình 3D,truyện ngắn cảm động,plot twist,chữa lành,voxel animation,Shorts",
        "desc_yt": "Ở góc phố này, có một chiếc máy bán hàng tự động đứt dây điện 5 năm rồi — nhưng cứ nửa đêm ai lạnh cóng ấn thử nút nào cũng rơi ra một chai sữa nóng hổi! 🥛✨\nTối hôm đó tôi vòng ra phía sau chiếc máy rỉ sét và vỡ òa trước bí mật ấm lòng nhất góc phố... 💛\n\nĐêm khuya lạnh thế này, điều gì làm bạn thấy ấm bụng và ấm lòng nhất? Comment nhé! 👇\n\nĐăng ký kênh @gocphokylavn để đón xem những câu chuyện kỳ lạ mới lúc 19:30!\n\n#GocPhoKyLa #OGocPhoNay #MayBanHangTuDong #SuaNong #ChuaLanh #HoatHinh3D #TruyenNgan #PlotTwist #Shorts #YouTubeShorts #VoxelAnimation\n",
        "cap_fb": "Máy bán hàng tự động ở góc phố đã đứt dây điện 5 năm rồi — nhưng cứ đêm lạnh ai ấn nút nào cũng rơi ra một chai sữa nóng hổi! 🥛✨\nTôi vòng ra phía sau chiếc máy cũ kiểm tra, và nụ cười của bà cụ sau cánh cửa gỗ nhỏ khiến ai xem cũng rưng rưng 💛\n\nBạn có đoán ra cú lật này không? Comment bên dưới nhé! 👇\n#GocPhoKyLa #OGocPhoNay #MayBanHangTuDong #SuaNong #ChuaLanh #HoatHinh3D #PlotTwist #ReelsVN\n",
        "lines": [
            ("L01", "hook_vending", 0.45,
             "Ở góc phố này, có một chiếc máy bán hàng tự động cũ kỹ đã đứt phích cắm suốt năm năm liền, màn hình lúc nào cũng tối đen.",
             ["Ở góc phố này, có máy bán hàng cũ", "đã đứt dây điện suốt 5 năm,", "màn hình lúc nào cũng tối đen."]),
            ("L02", "milk_rumor", 0.45,
             "Kỳ lạ thay, cứ nửa đêm ai lạnh cóng đi ngang ấn đại một nút, từ khe máy lại lăn ra một chai sữa nóng hổi bốc khói!",
             ["Kỳ lạ thay, cứ đêm khuya lạnh cóng", "ai ấn đại một nút, khe máy lại rơi ra", "một chai sữa nóng hổi bốc khói!"]),
            ("L03", "boy_presses", 0.45,
             "Tối gió mùa hôm đó tay tôi rét run. Quá tò mò, tôi tiến lại gần chiếc máy rỉ sét và bấm thử nút tròn màu đỏ.",
             ["Tối gió mùa hôm đó tay tôi rét run.", "Tôi tiến lại chiếc máy rỉ sét", "và bấm thử nút tròn màu đỏ."]),
            ("L04", "bottle_drops", 0.50,
             "Lộc cộc! Chỉ hai giây sau, một chai sữa trắng ấm nóng nghi ngút khói lăn ra gọn gàng ngay trong khe nhận hàng.",
             ["Lộc cộc! Chỉ hai giây sau,", "một chai sữa ấm nghi ngút khói", "lăn ra gọn gàng trong khe máy!"]),
            ("L05", "peek_back", 0.50,
             "Không tin vào mắt mình, tôi cầm đèn lồng rón rén vòng ra phía sau lưng chiếc máy bán hàng để kiểm tra dây điện.",
             ["Tôi cầm đèn lồng rón rén", "vòng ra phía sau chiếc máy cũ", "để kiểm tra xem điện nối ở đâu."]),
            ("L06", "twist_grandma", 0.55,
             "Tôi sững người rưng rưng! Không hề có phép màu nào cả — lưng máy thông thẳng vào ô cửa gỗ nhỏ căn bếp của một bà cụ tóc bạc!",
             ["Không hề có phép màu nào cả!", "Lưng máy thông thẳng vào ô cửa bếp", "của một bà cụ tóc bạc hiền hậu!"]),
            ("L07", "warm_chute", 0.50,
             "Bên cạnh chiếc nồi sữa đang sôi lăn tăn là một máng gỗ nhỏ nối thẳng ra khe máy, và bà vừa mỉm cười vẫy tay chào tôi.",
             ["Cạnh nồi sữa đang sôi lăn tăn", "là máng gỗ nhỏ nối ra khe máy,", "bà cụ khẽ mỉm cười vẫy tay chào tôi."]),
            ("L08", "why_grandma", 0.55,
             "Hóa ra ngày trước ông cụ hay bán sữa đêm cho cô chú quét rác. Máy hỏng đã lâu, nhưng bà không nỡ để ai về nhà với bụng đói rét.",
             ["Ngày trước ông cụ bán sữa đêm cho phố.", "Máy hỏng đã lâu, nhưng bà không nỡ", "để người đi đêm về nhà lạnh bụng."]),
            ("L09", "boy_sips", 0.55,
             "Tôi nâng chai sữa nóng thơm lừng cảm ơn bà cụ. Hơi ấm từ lòng bàn tay lan tỏa khiến cả con phố đêm như bừng sáng.",
             ["Tôi nâng chai sữa ấm cảm ơn bà.", "Hơi ấm lan tỏa khắp bàn tay", "làm cả con phố đêm bừng sáng."]),
            ("L10", "ending_cta", 2.10,
             "Có những cỗ máy đã ngừng chạy từ lâu, nhưng trái tim đứng phía sau nó thì chưa từng ngừng đập. Đêm nay bạn đã uống gì ấm bụng chưa?",
             ["Cỗ máy đã ngừng chạy từ lâu,", "nhưng trái tim phía sau vẫn ấm mãi...", "Đêm nay bạn có thấy ấm lòng không?"]),
        ],
    },
    {
        "ep": "EP017", "seed": 20277, "key_shift": 2, "sfx_mode": "mirror_smile",
        "title_yt": "Ở thị trấn này, chiếc gương đồng ngoài ngõ không soi ra mặt buồn mà chỉ hiện ra nụ cười... 🪞💛",
        "title_vi": "Ở thị trấn này, chiếc gương đồng ngoài ngõ không soi ra mặt buồn mà chỉ hiện ra nụ cười",
        "sched_hint": "2027-01-10T12:30:00Z (19:30 VN ngày 10/01/2027)",
        "tags": "Góc Phố Kỳ Lạ,Ở thị trấn này,chiếc gương nụ cười,anh họa sĩ,hoạt hình 3D,truyện ngắn chữa lành,plot twist,voxel animation,Shorts",
        "desc_yt": "Ở thị trấn này, trên bức tường gạch phủ dây leo có treo một chiếc gương đồng kỳ lạ — ai đang buồn bã đứng trước nó cũng thấy gương hiện ra một nụ cười rạng rỡ! 🪞💛\nTối hôm đó tôi bước tới chạm tay vào mặt gương — và cú lật phía sau khung kính khiến tôi cười rơi nước mắt! ✨\n\nHôm nay bạn đã dành cho mình một nụ cười thật tươi chưa? Comment chia sẻ nhé! 👇\n\nĐăng ký kênh @gocphokylavn để đón xem những câu chuyện kỳ lạ mới lúc 19:30!\n\n#GocPhoKyLa #OThiTranNay #ChiecGuongKyLa #ChuaLanh #HoatHinh3D #TruyenNgan #PlotTwist #Shorts #YouTubeShorts #VoxelAnimation\n",
        "cap_fb": "Chiếc gương đồng treo ngoài con ngõ cổ ai buồn bã soi vào cũng thấy hiện ra một nụ cười rạng rỡ vẫy tay chào lại! 🪞💛\nTôi thử giơ tay chạm vào mặt gương và sững người trước bí mật cực kỳ dễ thương của anh họa sĩ trẻ phía bên kia khung kính ✨\n\nHôm nay bạn đã mỉm cười chưa? Comment bên dưới nhé! 👇\n#GocPhoKyLa #OThiTranNay #ChiecGuongKyLa #ChuaLanh #HoatHinh3D #PlotTwist #ReelsVN\n",
        "lines": [
            ("L01", "hook_mirror", 0.45,
             "Ở thị trấn này, trên bức tường gạch cũ có treo một chiếc gương đồng vô cùng kỳ lạ: nó chưa bao giờ phản chiếu khuôn mặt buồn bã.",
             ["Ở thị trấn này, trên tường gạch cũ", "có chiếc gương đồng vô cùng kỳ lạ:", "nó chẳng bao giờ hiện khuôn mặt buồn!"]),
            ("L02", "smile_rumor", 0.45,
             "Bất kỳ ai đi làm về mệt mỏi đứng trước gương đều ngạc nhiên thấy trong gương là một nụ cười rạng rỡ đang vẫy tay chào lại.",
             ["Ai mệt mỏi đứng trước chiếc gương ấy", "đều bất ngờ thấy trong gương", "một nụ cười rạng rỡ vẫy tay chào lại!"]),
            ("L03", "boy_sad", 0.45,
             "Chiều hôm đó tôi bị điểm kém, bước lê thê trong con ngõ vắng với khuôn mặt ỉu xìu rồi dừng chân trước chiếc gương đồng.",
             ["Chiều đó tôi gặp chuyện buồn,", "bước lê thê trong con ngõ vắng", "rồi dừng chân trước chiếc gương đồng."]),
            ("L04", "mirror_waves", 0.50,
             "Quả nhiên! Dù tôi đang cúi gằm buồn bã, hình bóng sáng vàng bên trong khung gương vẫn mỉm cười thật tươi và giơ tay vẫy tôi!",
             ["Quả nhiên! Dù tôi đang buồn bã,", "hình bóng trong khung gương vẫn cười tươi", "và giơ tay vẫy chào đầy ấm áp!"]),
            ("L05", "touch_glass", 0.50,
             "Tim đập thình thịch, tôi bước sát lại đưa tay chạm nhẹ vào mặt kính. Ngay lập tức, cánh khung gỗ khẽ bật mở ra phía trong!",
             ["Tôi bước sát đưa tay chạm mặt kính.", "Ngay lập tức, khung kính đồng", "khẽ bật mở ra phía bên trong!"]),
            ("L06", "twist_painter", 0.55,
             "Tôi vỡ òa ngạc nhiên! Đó không phải gương thần, mà là ô cửa sổ trong suốt xưởng vẽ của một anh họa sĩ trẻ ngồi xe lăn!",
             ["Đó không phải gương thần nào cả!", "Mà là ô cửa sổ xưởng vẽ", "của một anh họa sĩ trẻ ngồi xe lăn!"]),
            ("L07", "sunshine_card", 0.50,
             "Anh cười hiền hậu, đưa qua khung cửa một tấm bưu thiếp vẽ mặt trời rực rỡ còn thơm mùi màu nước tặng tôi.",
             ["Anh cười hiền, đưa qua khung cửa", "tấm bưu thiếp vẽ mặt trời vàng rực", "còn thơm mùi màu nước tặng tôi."]),
            ("L08", "why_window", 0.55,
             "Hóa ra từ ngày đôi chân không thể ra phố, anh biến ô cửa sổ thành chiếc gương nụ cười để tặng niềm vui cho người đi đường mệt mỏi.",
             ["Từ ngày không thể đi lại ra phố,", "anh biến cửa sổ thành \"gương nụ cười\"", "để tiếp thêm niềm vui cho mọi người."]),
            ("L09", "both_smile", 0.55,
             "Nỗi buồn của tôi tan biến sạch sẽ. Tôi giơ cao tấm bưu thiếp mặt trời và mỉm cười thật rạng rỡ chào lại anh họa sĩ.",
             ["Nỗi buồn của tôi bỗng tan biến hết.", "Tôi giơ cao tấm bưu thiếp mặt trời", "và cười thật tươi chào lại anh."]),
            ("L10", "ending_cta", 2.10,
             "Đôi khi phép màu đơn giản chỉ là có ai đó mỉm cười với bạn trước. Hôm nay bạn đã tự thưởng cho mình một nụ cười chưa?",
             ["Phép màu đôi khi chỉ là có ai đó", "mỉm cười với bạn trước...", "Hôm nay bạn đã mỉm cười chưa?"]),
        ],
    },
    {
        "ep": "EP018", "seed": 20278, "key_shift": -2, "sfx_mode": "lighthouse_wind",
        "title_yt": "Ở góc phố này, ngọn hải đăng cách biển 50 cây số nhưng đêm nào cũng xoay đèn sáng rực... 🗼🌙",
        "title_vi": "Ở góc phố này, ngọn hải đăng cách biển 50 cây số nhưng đêm nào cũng xoay đèn sáng rực",
        "sched_hint": "2027-01-11T12:30:00Z (19:30 VN ngày 11/01/2027)",
        "tags": "Góc Phố Kỳ Lạ,Ở góc phố này,ngọn hải đăng giữa đất liền,ông lão thủy thủ,hoạt hình 3D,truyện ngắn cảm động,plot twist,chữa lành,voxel animation,Shorts",
        "desc_yt": "Ở góc phố này, trên ngọn đồi cách biển tận 50 cây số có một ngọn hải đăng sọc đỏ trắng đêm nào cũng xoay đèn sáng rực! 🗼🌙\nAi cũng tưởng ông cụ xây nhầm chỗ, cho tới đêm sương mù dày đặc hôm ấy tôi leo lên đỉnh tháp và nghe sự thật xúc động... 💛✨\n\nAi là 'ngọn hải đăng' soi sáng những lúc bạn lạc đường? Comment kể nhé! 👇\n\nĐăng ký kênh @gocphokylavn để đón xem những câu chuyện kỳ lạ mới lúc 19:30!\n\n#GocPhoKyLa #OGocPhoNay #NgonHaiDang #ChuaLanh #HoatHinh3D #TruyenNgan #PlotTwist #Shorts #YouTubeShorts #VoxelAnimation\n",
        "cap_fb": "Cách biển tận 50 cây số, không một giọt nước biển — vậy mà ngọn hải đăng sọc đỏ trắng trên đồi đêm nào cũng xoay đèn sáng rực! 🗼🌙\nTôi leo lên tháp hỏi bác thủy thủ già và nghe câu trả lời khiến cả thị trấn lặng đi vì xúc động 💛✨\n\nAi là ngọn hải đăng trong cuộc đời bạn? Comment bên dưới nhé! 👇\n#GocPhoKyLa #OGocPhoNay #NgonHaiDang #ChuaLanh #HoatHinh3D #PlotTwist #ReelsVN\n",
        "lines": [
            ("L01", "hook_lighthouse", 0.45,
             "Ở góc phố này, trên ngọn đồi cỏ cách biển tận năm mươi cây số lại đứng sừng sững một ngọn hải đăng sọc đỏ trắng.",
             ["Ở góc phố này, cách biển 50 cây số,", "trên ngọn đồi lại đứng sừng sững", "một ngọn hải đăng sọc đỏ trắng!"]),
            ("L02", "inland_rumor", 0.45,
             "Đêm nào luồng sáng vàng rực từ đỉnh tháp cũng quét vòng qua bầu trời. Ai cũng bật cười bảo làm gì có con tàu nào đi qua đất liền.",
             ["Đêm nào luồng sáng vàng cũng xoay tròn.", "Ai cũng cười bảo trên đất liền", "làm gì có con tàu nào lạc lối!"]),
            ("L03", "boy_climbs", 0.45,
             "Đêm sương mù dày đặc hôm đó, tò mò trước luồng sáng ấm áp ấy, tôi cầm đèn lồng men theo con dốc đá leo lên đỉnh đồi.",
             ["Đêm sương mù dày đặc hôm ấy,", "tôi men theo con dốc đá", "leo thẳng lên đỉnh đồi hải đăng."]),
            ("L04", "lantern_room", 0.50,
             "Đẩy cánh cửa gỗ bước lên phòng đèn, tôi thấy một chiếc đèn đồng xoay chậm rãi tỏa ra vầng sáng vàng rực xuyên màn sương.",
             ["Bước lên phòng đèn trên đỉnh tháp,", "chiếc đèn đồng khổng lồ xoay đều", "tỏa luồng sáng vàng xuyên màn sương."]),
            ("L05", "twist_sailor", 0.55,
             "Đứng cạnh ngọn đèn là bác thủy thủ già tóc bạc mặc áo len xanh, đang cẩn thận lau mặt kính rồi dõi mắt nhìn xuống chân đồi.",
             ["Cạnh ngọn đèn là bác thủy thủ già", "mặc áo len xanh, đang lau mặt kính", "rồi dõi mắt nhìn xuống chân đồi."]),
            ("L06", "misty_trails", 0.55,
             "Bác chỉ tay xuống những con đường mòn rừng tối mịt bên dưới — nơi từng tốp cô y tá trực đêm và các em nhỏ đang men theo ánh đèn bước về.",
             ["Bác chỉ xuống con đường rừng tối mịt,", "nơi các cô y tá trực đêm và học sinh", "đang men theo luồng sáng bước về nhà!"]),
            ("L07", "sailor_words", 0.55,
             "Bác hiền hậu bảo: Không phải soi cho tàu ngoài biển đâu cháu. Con đường đồi này hay sương mù, ta giữ ngọn đèn để chẳng ai lạc lối về nhà.",
             ["Bác mỉm cười hiền hậu bảo:", "\"Đường đồi hay sương mù lắm cháu,\"", "\"ta thắp đèn để ai cũng thấy lối về!\""]),
            ("L08", "warm_waves", 0.50,
             "Từ dưới con dốc mờ sương, ánh đèn pin của người đi đường khẽ chớp sáng hai nhịp như gửi lời cảm ơn lên đỉnh tháp.",
             ["Từ dưới con dốc mờ sương,", "ánh đèn pin người đi đường chớp sáng", "như gửi lời cảm ơn lên đỉnh tháp."]),
            ("L09", "golden_beam", 0.55,
             "Đứng bên cạnh bác thủy thủ già nhìn luồng sáng vàng quét ngang thung lũng, tôi thấy ngọn hải đăng giữa đất liền đẹp đến lạ thường.",
             ["Nhìn luồng sáng vàng quét qua thung lũng,", "tôi thấy ngọn hải đăng giữa đất liền", "thật sự đẹp và ấm áp đến lạ."]),
            ("L10", "ending_cta", 2.10,
             "Ngọn hải đăng đâu nhất thiết phải đứng bên bờ biển, miễn là nó soi sáng đường về cho ai đó. Ai là ngọn hải đăng của cuộc đời bạn?",
             ["Hải đăng chẳng cần đứng bên bờ biển,", "miễn là soi sáng đường về nhà...", "Ai là ngọn hải đăng của bạn?"]),
        ],
    },
    {
        "ep": "EP019", "seed": 20279, "key_shift": 3, "sfx_mode": "midnight_laundry",
        "title_yt": "Ở thị trấn này, tiệm giặt ủi cứ nửa đêm lại treo đầy áo thơm không chủ trước cửa... 👕✨",
        "title_vi": "Ở thị trấn này, tiệm giặt ủi cứ nửa đêm lại treo đầy áo thơm không chủ trước cửa",
        "sched_hint": "2027-01-13T12:30:00Z (19:30 VN ngày 13/01/2027)",
        "tags": "Góc Phố Kỳ Lạ,Ở thị trấn này,tiệm giặt nửa đêm,chiếc áo tử tế,hoạt hình 3D,truyện ngắn cảm động,plot twist,chữa lành,voxel animation,Shorts",
        "desc_yt": "Ở thị trấn này, cứ đúng 12 giờ đêm trước một tiệm giặt ủi nhỏ lại xuất hiện giá treo đầy áo sơ mi và áo khoác thơm phức kèm tấm bảng kỳ lạ: 'Cứ tự nhiên lấy'! 👕✨\nTôi nấp bên cột đèn chờ đến nửa đêm — và cảnh tượng ấm áp diễn ra trước mắt khiến cả con phố tràn ngập yêu thương... 💛\n\nBạn có từng nhận được một món quà tử tế từ người lạ chưa? Comment kể nhé! 👇\n\nĐăng ký kênh @gocphokylavn để đón xem những câu chuyện kỳ lạ mới lúc 19:30!\n\n#GocPhoKyLa #OThiTranNay #TiemGiatNuaDem #ChuaLanh #HoatHinh3D #TruyenNgan #PlotTwist #Shorts #YouTubeShorts #VoxelAnimation\n",
        "cap_fb": "Cứ đúng 12 giờ đêm, trước tiệm giặt nhỏ lại xuất hiện giá treo đầy áo khoác ấm và sơ mi là phẳng phiu không chủ... 👕✨\nTôi nấp bên cột đèn xem ai bày ra — và khoảnh khắc từng người hàng xóm lặng lẽ góp thêm chiếc áo mới khiến tim ấm rực 💛\n\nBạn thấy thế nào về góc phố tử tế này? Comment bên dưới nhé! 👇\n#GocPhoKyLa #OThiTranNay #TiemGiatNuaDem #ChuaLanh #HoatHinh3D #PlotTwist #ReelsVN\n",
        "lines": [
            ("L01", "hook_laundry", 0.45,
             "Ở thị trấn này, cứ đúng mười hai giờ đêm, trước cửa một tiệm giặt ủi nhỏ lại tự dưng mọc ra một giá treo đầy quần áo thơm phức.",
             ["Ở thị trấn này, cứ đúng 12 giờ đêm,", "trước tiệm giặt nhỏ lại hiện ra", "một giá treo đầy quần áo thơm phức!"]),
            ("L02", "free_sign", 0.45,
             "Áo khoác ấm, áo sơ mi trắng đều được là phẳng phiu, kẹp thêm tấm biển gỗ nhỏ: Cứ tự nhiên mang về nếu bạn đang cần.",
             ["Áo khoác ấm, sơ mi là phẳng phiu,", "kẹp tấm biển gỗ viết nắn nót:", "\"Cứ tự nhiên lấy nếu bạn đang cần.\""]),
            ("L03", "boy_hides", 0.45,
             "Lạ ở chỗ sáng hôm sau cả giá áo đều biến mất sạch sẽ. Tối hôm đó, tôi đứng nép sau cột đèn đường chờ đúng nửa đêm.",
             ["Sáng hôm sau giá áo lại biến mất.", "Tối hôm đó, tôi nép sau cột đèn", "kiên nhẫn chờ đúng thời khắc nửa đêm."]),
            ("L04", "door_opens", 0.50,
             "Mười một giờ năm mươi lăm phút, cánh cửa tiệm giặt khẽ mở. Chú chủ tiệm mặc tạp dề bước ra đẩy chiếc giá gỗ đầy áo ấm đặt dưới ánh đèn.",
             ["11 giờ 55, cửa tiệm giặt khẽ mở.", "Chú chủ tiệm đẩy chiếc giá gỗ", "treo đầy áo ấm ra dưới ánh đèn vàng."]),
            ("L05", "twist_neighbors", 0.55,
             "Bất ngờ hơn nữa! Từ hai đầu con phố, mấy cô chú hàng xóm lặng lẽ đi tới, treo thêm những chiếc khăn len và áo khoác sạch rồi cười hiền bước đi.",
             ["Bất ngờ thay! Từ hai đầu phố,", "mấy cô chú hàng xóm lặng lẽ bước tới", "treo thêm khăn len và áo khoác mới!"]),
            ("L06", "past_shirt", 0.55,
             "Hóa ra năm xưa lúc chú chủ tiệm tay trắng lên phố, từng có một người lạ tặng chú chiếc áo sơ mi trắng giúp chú xin được việc làm đầu tiên.",
             ["Năm xưa lúc chú tay trắng lên phố,", "một người lạ đã tặng chiếc sơ mi trắng", "giúp chú xin được việc làm đầu tiên."]),
            ("L07", "quiet_dignity", 0.55,
             "Giờ có tiệm giặt riêng, đêm nào chú cũng giặt là những bộ đồ người dân gửi tặng, treo sẵn nửa đêm để người khó khăn tự chọn mà không ngại ngùng.",
             ["Đêm nào chú cũng giặt là sạch sẽ", "quần áo cả phố gửi tặng, treo lúc khuya", "để ai cần cứ lấy mà không ngại ngùng."]),
            ("L08", "grateful_worker", 0.50,
             "Lát sau, một anh thanh niên đi làm ca đêm ngang qua khẽ chọn chiếc áo khoác ấm, cúi đầu cảm ơn tấm biển gỗ rồi bước đi đầy tự tin.",
             ["Một anh công nhân ca đêm đi ngang", "chọn chiếc áo khoác ấm, cúi chào", "rồi bước tiếp vào đêm đầy tự tin."]),
            ("L09", "boy_hangs", 0.55,
             "Lòng ấm rực, tôi chạy về lấy chiếc khăn len dự phòng treo lên giá gỗ rồi mỉm cười nhìn góc phố đêm bình yên.",
             ["Lòng ấm rực, tôi treo thêm chiếc khăn", "lên giá gỗ rồi mỉm cười", "nhìn góc phố đêm thật bình yên."]),
            ("L10", "ending_cta", 2.10,
             "Sự tử tế đẹp nhất là khi người cho không cần kể tên, còn người nhận vẫn giữ trọn niềm kiêu hãnh. Bạn có yêu góc phố này không?",
             ["Tử tế đẹp nhất là người cho ẩn danh,", "còn người nhận giữ trọn tự trọng...", "Bạn có yêu góc phố này không?"]),
        ],
    },
    {
        "ep": "EP020", "seed": 20280, "key_shift": 5, "sfx_mode": "paper_blossoms",
        "title_yt": "Ở góc phố này, cây cổ thụ khô héo mùa đông nào cũng tự nở hoa đủ màu... 🌸🌳",
        "title_vi": "Ở góc phố này, cây cổ thụ khô héo mùa đông nào cũng tự nở hoa đủ màu",
        "sched_hint": "2027-01-14T12:30:00Z (19:30 VN ngày 14/01/2027)",
        "tags": "Góc Phố Kỳ Lạ,Ở góc phố này,cây cổ thụ nở hoa giấy,tuổi thơ,hoạt hình 3D,truyện ngắn cảm động,plot twist,chữa lành,voxel animation,Shorts",
        "desc_yt": "Ở góc phố này, cây cổ thụ già giữa quảng trường đã khô héo nhiều năm — nhưng cứ mỗi sáng mùa đông lạnh giá, cả tán cây lại nở rộ hàng trăm bông hoa đủ màu rực rỡ! 🌸🌳\nĐêm đông hôm đó tôi thức trắng canh dưới gốc cây và vỡ òa trước bí mật đáng yêu nhất tuổi thơ... 💛✨\n\nCó một kỷ niệm tuổi thơ nào vẫn luôn nở hoa trong tim bạn không? Comment kể nhé! 👇\n\nĐăng ký kênh @gocphokylavn để đón xem những câu chuyện kỳ lạ mới lúc 19:30!\n\n#GocPhoKyLa #OGocPhoNay #CayCoThuNoHoa #TuoiTho #ChuaLanh #HoatHinh3D #TruyenNgan #PlotTwist #Shorts #YouTubeShorts #VoxelAnimation\n",
        "cap_fb": "Cây cổ thụ già giữa quảng trường đã trụi lá nhiều năm, vậy mà cứ mỗi sáng mùa đông lại nở rộ hàng trăm bông hoa đủ màu! 🌸🌳\nTôi thức trắng canh dưới quảng trường đêm lạnh — và nhóm 'tiên hoa' tí hon xuất hiện khiến ai xem xong cũng nhớ tuổi thơ da diết 💛✨\n\nKỷ niệm tuổi thơ đẹp nhất của bạn là gì? Comment bên dưới nhé! 👇\n#GocPhoKyLa #OGocPhoNay #CayCoThuNoHoa #TuoiTho #ChuaLanh #HoatHinh3D #PlotTwist #ReelsVN\n",
        "lines": [
            ("L01", "hook_tree", 0.45,
             "Ở góc phố này, giữa quảng trường có một cây cổ thụ già đã khô cằn trụi lá suốt nhiều năm, chẳng còn đâm chồi nảy lộc nữa.",
             ["Ở góc phố này, giữa quảng trường", "có cây cổ thụ già đã khô cằn", "trụi lá suốt nhiều năm nay."]),
            ("L02", "winter_bloom", 0.45,
             "Vậy mà kỳ lạ thay, cứ mỗi sáng mùa đông giá rét, cả thị trấn lại trầm trồ khi thấy trên cành cây khô nở rộ hàng trăm bông hoa rực rỡ!",
             ["Vậy mà cứ mỗi sáng mùa đông rét,", "cả thị trấn lại trầm trồ khi thấy", "cành cây khô nở đầy hoa rực rỡ!"]),
            ("L03", "boy_watches", 0.45,
             "Người ta gọi đó là phép màu mùa đông. Quá tò mò, đêm lạnh hôm ấy tôi xách đèn lồng ngồi nấp bên ghế đá quảng trường chờ xem.",
             ["Người ta gọi đó là phép màu mùa đông.", "Đêm lạnh hôm ấy, tôi xách đèn lồng", "ngồi chờ bên quảng trường vắng."]),
            ("L04", "tiptoe_shadows", 0.50,
             "Nửa đêm, từ con hẻm nhỏ vang lên tiếng cười khúc khích khe khẽ. Vài bóng dáng nhỏ xíu rón rén chạy tới vây quanh gốc cây cổ thụ.",
             ["Nửa đêm, tiếng cười khúc khích vang lên.", "Vài bóng dáng nhỏ xíu rón rén", "chạy tới vây quanh gốc cây cổ thụ!"]),
            ("L05", "twist_kids", 0.55,
             "Tôi bật sáng đèn lồng rồi mỉm cười xúc động! Không phải phép thuật nào cả, mà là cô giáo già cùng đám trẻ nhỏ trong xóm mang theo giỏ hoa giấy!",
             ["Không phải phép thuật nào cả!", "Đó là cô giáo già cùng tụi nhỏ", "mang theo giỏ hoa giấy đủ sắc màu!"]),
            ("L06", "tying_flowers", 0.55,
             "Từng bạn nhỏ trèo lên chiếc thang gỗ thấp, cẩn thận buộc hàng trăm bông hoa giấy gấp thủ công lên từng nhánh cây khẳng khiu.",
             ["Từng bạn nhỏ cẩn thận buộc lên cành", "hàng trăm bông hoa giấy gấp thủ công", "rực rỡ sắc hồng, vàng, xanh biếc."]),
            ("L07", "why_flowers", 0.55,
             "Hóa ra cây cổ thụ này từng che mát cho bao thế hệ trẻ con vui chơi. Tụi nhỏ sợ mùa đông cây buồn và cô đơn nên cùng nhau gấp hoa tặng cây.",
             ["Cây từng che mát cho bao thế hệ trẻ nhỏ.", "Tụi nhỏ sợ mùa đông cây cô đơn", "nên đêm nào cũng gấp hoa tặng cây!"]),
            ("L08", "boy_joins", 0.50,
             "Mắt cay cay, tôi vội bước tới đỡ chiếc thang gỗ rồi xin một bông hoa giấy màu vàng gắn lên cành cao nhất cùng đám trẻ.",
             ["Tôi vội chạy tới phụ giữ thang gỗ", "rồi gắn một bông hoa giấy vàng tươi", "lên nhánh cao nhất cùng tụi nhỏ."]),
            ("L09", "blooming_square", 0.55,
             "Dưới ánh đèn đường vàng ấm, cả cây cổ thụ già bừng sáng rực rỡ như một khu vườn mùa xuân ngay giữa đêm đông lạnh giá.",
             ["Dưới ánh đèn vàng ấm áp,", "cây cổ thụ già bừng sáng rực rỡ", "như khu vườn xuân giữa đêm đông."]),
            ("L10", "ending_cta", 2.10,
             "Cây có thể già đi, nhưng ký ức đẹp mà nó trao cho ta thì mãi mãi nở hoa. Có kỷ niệm tuổi thơ nào bạn vẫn luôn giữ trong tim không?",
             ["Cây có thể già đi theo năm tháng,", "nhưng kỷ niệm đẹp thì mãi nở hoa...", "Tuổi thơ bạn có kỷ niệm nào đáng nhớ?"]),
        ],
    },
]

BUILD_TMPL = '''import argparse, json, os, subprocess as sp, sys, time
from pathlib import Path

EP_DIR = Path(__file__).resolve().parent
TOTAL_FRAMES = int(json.loads((EP_DIR / "timeline.json").read_text(encoding="utf-8"))["total_frames"])

def main():
    p = argparse.ArgumentParser()
    p.add_argument("--width", type=int, choices=[540, 720, 1080, 1440], default=1440)
    p.add_argument("--threads", type=int, default=12)
    p.add_argument("--start", type=int, default=0)
    p.add_argument("--end", type=int, default=TOTAL_FRAMES)
    p.add_argument("--no-subs", action="store_true")
    p.add_argument("--tag", default="")
    args = p.parse_args()

    os.environ["OMP_NUM_THREADS"] = str(args.threads)
    src, exe = EP_DIR / "{ep_low}.cpp", EP_DIR / "{ep_low}.exe"
    if not exe.exists() or src.stat().st_mtime > exe.stat().st_mtime:
        sp.run(["g++", "-std=gnu++17", "-w", "-O3", "-ffast-math", "-fopenmp", str(src), "-o", str(exe)], check=True)

    w, h = args.width, args.width * 16 // 9
    frames = args.end - args.start
    dur = frames / 24.0
    out_mp4 = EP_DIR / f"{ep_up}-{{w}}p{{('-' + args.tag) if args.tag else ''}}.mp4"
    vf_parts = [f"scale={{w}}:{{h}}:out_color_matrix=bt709:flags=lanczos+accurate_rnd", "eq=contrast=1.05:saturation=1.08"]
    if not args.no_subs:
        vf_parts.append("ass=subtitles.ass:fontsdir=../fonts")
    if args.start == 0 and args.end == TOTAL_FRAMES:
        vf_parts += ["fade=t=in:st=0:d=0.45", f"fade=t=out:st={{dur - 1.05:.3f}}:d=1.05"]
    vf_parts.append("format=yuv420p")

    cmd = [
        "ffmpeg", "-y", "-v", "error", "-nostdin",
        "-f", "rawvideo", "-pixel_format", "rgb24", "-framerate", "24", "-video_size", f"{{w}}x{{h}}", "-i", "pipe:0",
        "-ss", f"{{args.start / 24.0:.3f}}", "-t", f"{{dur:.3f}}", "-i", "mix_full.wav",
        "-vf", ",".join(vf_parts),
        "-c:v", "libx264", "-crf", "16", "-preset", "veryfast", "-threads", "4",
        "-colorspace", "bt709", "-color_primaries", "bt709", "-color_trc", "bt709",
        "-af", "loudnorm=I=-15:TP=-1.5:LRA=8,aresample=48000",
        "-c:a", "aac", "-b:a", "192k", "-movflags", "+faststart", str(out_mp4),
    ]
    t0 = time.monotonic()
    with sp.Popen(cmd, stdin=sp.PIPE, cwd=str(EP_DIR)) as enc:
        try:
            sp.run([str(exe), str(w), "a", str(args.start), str(args.end)], stdout=enc.stdin, check=True)
        finally:
            enc.stdin.close()
        if enc.wait() != 0:
            sys.exit("FFmpeg failed!")
    dt = time.monotonic() - t0
    nb = int(sp.check_output(["ffprobe", "-v", "error", "-select_streams", "v:0", "-show_entries", "stream=nb_frames", "-of", "csv=p=0", str(out_mp4)], text=True).strip())
    if nb != frames:
        sys.exit(f"Frame mismatch: {{nb}} != {{frames}}")
    print(f"DONE {{out_mp4.name}} | {{frames}} frames ({{dur:.2f}}s) | {{dt:.1f}}s ({{frames/dt:.2f}} fps) | {{out_mp4.stat().st_size/1024/1024:.2f}} MB")

if __name__ == "__main__":
    main()
'''


def probe_duration(path: Path) -> float:
    return float(sp.check_output(["ffprobe", "-v", "error", "-show_entries", "format=duration", "-of", "csv=p=0", str(path)], text=True).strip())


def fmt_ass(sec: float) -> str:
    h = int(sec // 3600)
    m = int((sec % 3600) // 60)
    s = sec % 60
    return f"{h}:{m:02d}:{s:05.2f}"


def wrap_chunk(txt: str, max_len: int = 34) -> str:
    if len(txt) <= max_len:
        return txt
    words = txt.split(" ")
    mid = len(txt) / 2.0
    best_i, best_d, acc = 1, 999, 0
    for i in range(1, len(words)):
        acc += len(words[i - 1]) + (1 if i > 1 else 0)
        if abs(acc - mid) < best_d:
            best_d, best_i = abs(acc - mid), i
    return " ".join(words[:best_i]) + r"\N" + " ".join(words[best_i:])


def build_music_sfx(ep_dir: Path, dur: float, seed: int, key_shift: int, sfx_mode: str, timeline: list):
    N = int(round(R * dur))
    rng = np.random.default_rng(seed)
    bgm = np.zeros((N, 2), dtype=np.float64)
    sfx = np.zeros((N, 2), dtype=np.float64)

    def clock(d): return np.arange(max(1, int(R * d))) / R
    def add(buf, st, v, pan=0.0):
        i = int(round(st * R))
        n = min(len(v), N - i)
        if n < 2: return
        if i < 0: v = v[-i:]; n += i; i = 0
        buf[i:i+n, 0] += v[:n] * np.sqrt(max(0.0, 1.0 - pan))
        buf[i:i+n, 1] += v[:n] * np.sqrt(max(0.0, 1.0 + pan))
    def env(t, att, dec, fall=0.04):
        return (1.0 - np.exp(-t / max(1e-4, att))) * np.exp(-t / max(1e-4, dec)) * np.clip((t[-1] - t) / max(1e-4, fall), 0.0, 1.0)
    def noise(d, lo, hi):
        x = rng.normal(size=max(16, int(R * d)))
        y = signal.sosfilt(signal.butter(2, [lo, hi], btype="bandpass", fs=R, output="sos"), x)
        return y / (y.std() + 1e-7)
    def piano(st, note, amp=0.050, dec=0.96, pan=0.0):
        t = clock(min(4.0, dec * 3.6 + 0.2))
        hz = 440.0 * 2.0 ** ((note + key_shift - 69) / 12.0)
        w = 2.0 * pi * hz * t
        v = (0.74*np.sin(w + 0.16*np.exp(-t*7)*np.sin(2.002*w)) + 0.20*np.sin(2.001*w)*np.exp(-3.4*t) + 0.08*np.sin(3.005*w)*np.exp(-7.5*t)) * env(t, 0.005, dec, 0.06)
        add(bgm, st, v * amp, pan)
    def strings(st, note, amp=0.025, d=2.3, pan=0.0):
        t = clock(d + 0.8)
        hz = 440.0 * 2.0 ** ((note + key_shift - 69) / 12.0)
        w = 2.0 * pi * hz * t + 0.014 * np.sin(2.0 * pi * 4.4 * t)
        v = 0.25 * sum(np.sin(w * f + f * 2.0) + 0.16 * np.sin(2.0 * w * f) for f in (0.996, 0.999, 1.0015, 1.004))
        add(bgm, st, v * amp * np.clip(t / 0.48, 0.0, 1.0) * np.clip((t[-1] - t) / 0.62, 0.0, 1.0), pan)
    def bell(st, note, amp=0.030, dec=1.50, pan=0.0, buf=bgm):
        t = clock(dec * 3.2 + 0.2)
        hz = 440.0 * 2.0 ** ((note + key_shift - 69) / 12.0)
        w = 2.0 * pi * hz * t
        v = (0.72*np.sin(w) + 0.20*np.sin(2.756*w)*np.exp(-4.5*t) + 0.08*np.sin(5.404*w)*np.exp(-9.0*t)) * env(t, 0.002, dec, 0.08)
        add(buf, st, v * amp, pan)

    chords = [
        (38,45,50,53),(34,46,50,53),(43,50,55,58),(33,45,52,55),
        (38,45,50,53),(36,48,52,55),(34,46,50,57),(33,45,52,55),
        (38,45,50,53),(43,50,55,58),(34,46,50,53),(33,45,52,55),
        (34,46,53,57),(36,48,55,60),(45,52,57,60),(38,50,53,57),
        (34,46,53,62),(36,48,55,60),(41,48,57,64),(36,48,55,60),
        (34,46,53,57),(45,52,57,60),(43,50,55,58),(36,48,55,60),
        (34,46,53,57),(36,48,55,60),(41,48,57,64),(41,48,57,62),
    ]
    melody = [
        [(0.0,74),(1.05,77)],[(0.0,76),(1.05,74)],[(0.0,70),(0.75,74),(1.45,79)],[(0.0,76),(1.05,73)],
        [(0.0,74),(1.05,69)],[(0.0,72),(1.05,76)],[(0.0,77),(1.05,74)],[(0.0,73),(1.05,69)],
        [(0.0,74)],[(0.0,70),(1.05,67)],[(0.0,69),(1.05,70)],[(0.0,73)],
        [(0.0,77),(0.7,81),(1.4,84)],[(0.0,82),(0.7,81),(1.4,79)],[(0.0,81),(0.7,79),(1.4,76)],[(0.0,77),(0.7,81),(1.4,86)],
        [(0.0,84),(0.7,81),(1.4,77)],[(0.0,79),(0.7,81),(1.4,84)],[(0.0,86),(0.7,84),(1.4,81)],[(0.0,79),(1.05,76)],
        [(0.0,77),(0.7,81),(1.4,84)],[(0.0,81),(1.05,79)],[(0.0,77),(1.05,79)],[(0.0,81),(1.05,79)],
        [(0.0,77),(0.7,81),(1.4,84)],[(0.0,81),(1.05,79)],[(0.0,77),(1.05,81)],[(0.0,77)],
    ]
    BAR = dur / len(chords)
    for i, ch in enumerate(chords):
        st = i * BAR
        inten = 0.72 if i < 8 else (0.82 if i < 12 else (1.06 if i < 25 else 1.12))
        for j, n in enumerate(ch):
            strings(st + j*0.04, n + (12 if j==0 else 0), amp=(0.017 if i<12 else 0.025)*inten, d=BAR*1.06, pan=(-0.45 if j%2==0 else 0.45))
        for k, n in enumerate([ch[0], ch[2], ch[3], ch[2]]):
            if 8 <= i <= 11 and k in (1, 3): continue
            piano(st + k*(BAR/4.0), n + (12 if k>0 else 0), amp=(0.032 if k==0 else 0.020)*inten, dec=0.94, pan=(-0.22 if k%2==0 else 0.22))
        for dt_m, mn in melody[i]:
            piano(st + dt_m, mn, amp=0.046*inten, dec=1.22, pan=-0.08)
            if i in (0, 2, 12, 15, 18, 20, 24, 26, 27):
                bell(st + dt_m + 0.015, mn + 12, amp=0.016*inten, dec=1.50, pan=0.25)

    t_all = clock(dur)
    fade_amb = np.clip(t_all / 1.0, 0, 1) * np.clip((dur - t_all) / 2.0, 0, 1)
    t_twist = timeline[5]["t_start"] if sfx_mode in ("vending_milk", "mirror_smile") else timeline[4]["t_start"]

    if sfx_mode == "vending_milk":
        add(sfx, 0.0, noise(dur, 180, 740) * 0.008 * fade_amb, -0.45)
        # Button press click (L03) + rolling glass milk bottle clunk-clunk (L04)!
        tc = clock(0.06)
        add(sfx, timeline[2]["t_end"] - 0.6, np.sin(2*pi*1200*tc) * env(tc, 0.001, 0.012, 0.005) * 0.045, 0.0)
        for off in (0.2, 0.55):
            tb = clock(0.18)
            add(sfx, timeline[3]["t_start"] + off, (0.5*np.sin(2*pi*520*tb) + 0.5*noise(0.18, 600, 3200)) * env(tb, 0.004, 0.045, 0.02) * 0.042, 0.1)
    elif sfx_mode == "mirror_smile":
        add(sfx, 0.0, noise(dur, 150, 620) * 0.006 * fade_amb, -0.45)
        # Magical warm chime when reflection smiles (L04) + gentle window frame latch click (L05)!
        for idx, n in enumerate((81, 84, 88)): bell(timeline[3]["t_start"] + 1.4 + idx*0.09, n, amp=0.022, dec=1.1, pan=0.0, buf=sfx)
        tc = clock(0.12)
        add(sfx, timeline[4]["t_end"] - 0.8, noise(0.12, 500, 2600) * env(tc, 0.005, 0.04, 0.02) * 0.036, 0.0)
    elif sfx_mode == "lighthouse_wind":
        # Misty hilltop wind + gentle lighthouse beam hum + distant double flashlight chime!
        for sgn in (-1, 1): add(sfx, 0.0, noise(dur, 160, 820) * 0.009 * (0.7 + 0.3*np.sin(t_all*0.7)) * fade_amb, sgn*0.6)
        for idx, n in enumerate((76, 83)): bell(timeline[7]["t_start"] + 1.4 + idx*0.25, n, amp=0.024, dec=1.2, pan=-0.2, buf=sfx)
    elif sfx_mode == "midnight_laundry":
        add(sfx, 0.0, noise(dur, 140, 580) * 0.007 * fade_amb, -0.45)
        # Midnight bell chime (L04) + gentle wooden rack wheel roll!
        for k in range(3): bell(timeline[3]["t_start"] + 0.3 + k*0.65, 69, amp=0.024, dec=1.6, pan=0.25, buf=sfx)
    else:  # paper_blossoms
        add(sfx, 0.0, noise(dur, 200, 880) * 0.008 * fade_amb, -0.45)
        # Crisp gentle paper rustling & magical winter chimes (L05 & L06)!
        for ts in (timeline[4]["t_start"] + 1.2, timeline[5]["t_start"] + 1.0):
            tp = clock(0.35)
            add(sfx, ts, noise(0.35, 1800, 6200) * env(tp, 0.02, 0.14, 0.06) * 0.022, 0.15)

    for idx, n in enumerate((77, 81, 84, 89)):
        bell(t_twist + 0.3 + idx * 0.11, n, amp=0.020, dec=2.0, pan=(-0.25 + idx * 0.16), buf=sfx)

    for buf in (bgm, sfx):
        for d, g in ((0.055, 0.10), (0.140, 0.08), (0.240, 0.06), (0.36, 0.04)):
            j = int(R * d); buf[j:] += buf[:-j, ::-1] * g
    fade = np.linspace(1.0, 0.0, int(2.2 * R))[:, None]
    bgm[-len(fade):] *= fade; sfx[-len(fade):] *= fade
    bgm_out, sfx_out = np.tanh(bgm * 1.45), np.tanh(sfx * 1.45)
    wav_write(ep_dir / "bgm.wav", R, np.int16(bgm_out * 30000))
    wav_write(ep_dir / "sfx.wav", R, np.int16(sfx_out * 30000))

    vr, vdata = wav_read(ep_dir / "voice.wav")
    vfloat = np.pad(vdata.astype(np.float64) / 32768.0, ((0, max(0, N - len(vdata))), (0, 0)))[:N]
    v_env = signal.fftconvolve(np.abs(vfloat).mean(axis=1), np.ones(int(R * 0.25)) / int(R * 0.25), mode="same")
    duck = np.clip(1.0 - 0.56 * np.clip(v_env / 0.045, 0.0, 1.0), 0.42, 1.0)[:, None]
    mix = np.tanh((vfloat * 0.92 + bgm_out * 0.34 * duck + sfx_out * 0.50) * 1.18)
    wav_write(ep_dir / "mix_full.wav", R, np.int16(mix * 31000))


def main():
    print(f"Loading Piper voice once for EP016-EP020: {MODEL_PATH.name}", flush=True)
    voice = PiperVoice.load(str(MODEL_PATH), config_path=str(CONFIG_PATH))
    cfg = SynthesisConfig(noise_scale=0.62, noise_w_scale=0.75, length_scale=0.95)

    summary = {}
    for ep_cfg in EPISODES:
        ep = ep_cfg["ep"]
        ep_dir = ROOT / ep
        clips_dir = ep_dir / "voice_clips"
        clips_dir.mkdir(parents=True, exist_ok=True)
        timeline, wav_inputs = [], []
        t_cursor = 0.48

        for line_id, tag, pause_after, text, chunks in ep_cfg["lines"]:
            raw_wav = clips_dir / f"{line_id}_piper.wav"
            clean_wav = clips_dir / f"{line_id}_clean.wav"
            with wave.open(str(raw_wav), "wb") as wf:
                voice.synthesize_wav(text, wf, syn_config=cfg)
            sp.run([
                "ffmpeg", "-y", "-v", "error", "-i", str(raw_wav),
                "-af", "silenceremove=start_periods=1:start_threshold=-45dB:start_silence=0.03,areverse,silenceremove=start_periods=1:start_threshold=-45dB:start_silence=0.05,areverse,highpass=f=75,equalizer=f=185:width_type=o:width=1.2:g=2.5,equalizer=f=3200:width_type=o:width=1.4:g=1.8,acompressor=threshold=-18dB:ratio=2.5:attack=10:release=120,aresample=48000",
                "-ac", "2", "-c:a", "pcm_s16le", str(clean_wav),
            ], check=True)
            dur = probe_duration(clean_wav)
            t_s, t_e = round(t_cursor, 3), round(t_cursor + dur, 3)
            timeline.append({"id": line_id, "tag": tag, "t_start": t_s, "t_end": t_e, "dur": round(dur, 3), "pause_after": pause_after, "text": text, "chunks": chunks})
            wav_inputs.append((t_s, clean_wav))
            t_cursor = t_e + pause_after

        total_frames = int(round(t_cursor * 24))
        total_sec = round(total_frames / 24.0, 3)

        cmd = ["ffmpeg", "-y", "-v", "error", "-f", "lavfi", "-t", str(total_sec), "-i", "anullsrc=r=48000:cl=stereo"]
        for _, wp in wav_inputs: cmd += ["-i", str(wp)]
        filters, mix_labels = [], ["[0:a]"]
        for idx, (ts, _) in enumerate(wav_inputs, start=1):
            ms = int(round(ts * 1000))
            filters.append(f"[{idx}:a]adelay={ms}|{ms}[a{idx}]")
            mix_labels.append(f"[a{idx}]")
        filters.append(f"{''.join(mix_labels)}amix=inputs={len(mix_labels)}:duration=first:normalize=0[outa]")
        cmd += ["-filter_complex", ";".join(filters), "-map", "[outa]", "-ar", "48000", "-ac", "2", "-c:a", "pcm_s16le", str(ep_dir / "voice.wav")]
        sp.run(cmd, check=True)

        ass_header = """[Script Info]
ScriptType: v4.00+
PlayResX: 1440
PlayResY: 2560
WrapStyle: 2
ScaledBorderAndShadow: yes

[V4+ Styles]
Format: Name, Fontname, Fontsize, PrimaryColour, SecondaryColour, OutlineColour, BackColour, Bold, Italic, Underline, StrikeOut, ScaleX, ScaleY, Spacing, Angle, BorderStyle, Outline, Shadow, Alignment, MarginL, MarginR, MarginV, Encoding
Style: Main,Anton,116,&H00FFFFFF,&H0000D7FF,&H00100E16,&H96000000,0,0,0,0,100,100,2,0,1,9,4,2,80,80,430,1
Style: Quote,Anton,122,&H0062DEFF,&H00FFFFFF,&H00181008,&HA000000,0,0,0,0,100,100,2,0,1,10,5,2,80,80,430,1

[Events]
Format: Layer, Start, End, Style, Name, MarginL, MarginR, MarginV, Effect, Text
"""
        ass_lines = []
        for item in timeline:
            weights = [max(4, len(c)) for c in item["chunks"]]
            wsum, cur = sum(weights), item["t_start"]
            for c, w in zip(item["chunks"], weights):
                nxt = cur + item["dur"] * (w / wsum)
                style = "Quote" if ('"' in c or "!" in c) else "Main"
                ass_lines.append(f"Dialogue: 0,{fmt_ass(cur)},{fmt_ass(nxt)},{style},,0,0,0,,{{\\fad(80,80)}}{wrap_chunk(c, 34)}")
                cur = nxt
        (ep_dir / "subtitles.ass").write_text(ass_header + "\n".join(ass_lines) + "\n", encoding="utf-8")

        meta = {
            "episode": ep, "channel": "Góc Phố Kỳ Lạ", "title_vi": ep_cfg["title_vi"],
            "voice": "piper:minhquang", "fps": 24, "total_sec": total_sec, "total_frames": total_frames, "lines": timeline
        }
        (ep_dir / "timeline.json").write_text(json.dumps(meta, ensure_ascii=False, indent=2), encoding="utf-8")

        build_music_sfx(ep_dir, total_sec, ep_cfg["seed"], ep_cfg["key_shift"], ep_cfg["sfx_mode"], timeline)

        (ep_dir / f"build_{ep.lower()}.py").write_text(BUILD_TMPL.format(ep_low=ep.lower(), ep_up=ep), encoding="utf-8")
        (ep_dir / "description_yt.txt").write_text(ep_cfg["desc_yt"], encoding="utf-8")
        (ep_dir / "caption_fb.txt").write_text(ep_cfg["cap_fb"], encoding="utf-8")
        (ep_dir / "upload_info.txt").write_text(
            f"=== UPLOAD INFO — GÓC PHỐ KỲ LẠ {ep} ===\n"
            f"TITLE: {ep_cfg['title_yt']}\n"
            f"TAGS: {ep_cfg['tags']}\n"
            f"VIDEO: Goc-Pho-Ky-La\\{ep}\\{ep}-1440p.mp4\n"
            f"THUMBNAIL: Goc-Pho-Ky-La\\{ep}\\Thumbnail_YT.jpg\n"
            f"SUGGESTED SCHEDULE: {ep_cfg['sched_hint']}\n",
            encoding="utf-8",
        )
        beats = [round(it["t_end"] + it["pause_after"] * 0.5, 2) for it in timeline[:-1]]
        summary[ep] = {"frames": total_frames, "sec": total_sec, "cuts": beats}
        print(f"READY {ep}: {total_sec:.3f}s ({total_frames} frames) | cuts={beats}", flush=True)

    print("\n=== ALL 5 GOC PHO KY LA EP016-EP020 PACKAGES COMPLETE ===")
    print(json.dumps(summary, indent=2))


if __name__ == "__main__":
    main()
