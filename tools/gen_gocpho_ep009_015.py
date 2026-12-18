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
        "ep": "EP009", "seed": 20269, "key_shift": 0, "sfx_mode": "rain_dog",
        "title_yt": "Ở góc phố này, chiếc ô màu đỏ luôn tự bật mở mỗi khi trời đổ mưa... ☂️🌧️",
        "title_vi": "Ở góc phố này, chiếc ô màu đỏ luôn tự bật mở mỗi khi trời đổ mưa",
        "sched_hint": "2026-12-29T12:30:00Z (19:30 VN ngày 29/12/2026)",
        "tags": "Góc Phố Kỳ Lạ,Ở góc phố này,chiếc ô màu đỏ,chú chó trung thành,hoạt hình 3D,truyện ngắn bí ẩn,plot twist,chữa lành,voxel animation,Shorts",
        "desc_yt": "Ở góc phố này, có một chiếc ô màu đỏ trên ghế đá luôn tự bật mở mỗi khi trời đổ mưa... ☂️🌧️\nNgười ta đồn có bóng ma tốt bụng đứng sau chiếc ghế ấy — cho tới tối mưa tầm tã hôm đó tôi cúi xuống gầm ghế và bật cười rưng rưng! 🐶❤️\n\nBạn có từng gặp một chú chó thông minh và tình cảm như thế chưa? Comment kể mình nghe nhé! 👇\n\nĐăng ký kênh @gocphokylavn để đón xem những câu chuyện kỳ lạ mới lúc 19:30!\n\n#GocPhoKyLa #OGocPhoNay #ChiecOMauDo #ChuaLanh #HoatHinh3D #TruyenNgan #PlotTwist #Shorts #YouTubeShorts #VoxelAnimation\n",
        "cap_fb": "Ở góc phố này, có một chiếc ô màu đỏ trên ghế đá cứ trời mưa là tự bật mở che cho người lạ... ☂️🌧️\nTối mưa hôm đó tôi cúi xuống nhìn phía sau ghế — và nhân vật bí ẩn giật sợi dây dù khiến ai xem xong cũng ấm lòng 🐶❤️\n\nBạn có từng gặp một chú chó thông minh thế này chưa? Comment bên dưới nhé! 👇\n#GocPhoKyLa #OGocPhoNay #ChiecOMauDo #ChuaLanh #HoatHinh3D #PlotTwist #ReelsVN\n",
        "lines": [
            ("L01", "hook_umbrella", 0.45,
             "Ở góc phố này, có một chiếc ô màu đỏ buộc trên ghế đá, cứ trời đổ mưa là nó lại tự bật mở che cho người qua đường.",
             ["Ở góc phố này,", "có chiếc ô đỏ buộc trên ghế đá,", "cứ trời mưa là tự bật mở!"]),
            ("L02", "ghost_rumor", 0.45,
             "Mọi người đều giật mình sợ hãi, đồn rằng có một bàn tay vô hình đứng sau chiếc ghế đá mỗi đêm mưa.",
             ["Mọi người đều giật mình sợ hãi,", "đồn rằng có bàn tay vô hình", "đứng sau chiếc ghế mỗi đêm mưa."]),
            ("L03", "boy_rain", 0.45,
             "Tối hôm đó trời đổ cơn mưa rào bất chợt. Tôi vội chạy tới ngồi phịch xuống chiếc ghế đá lạnh ngắt để nghỉ chân.",
             ["Tối đó trời đổ cơn mưa bất chợt.", "Tôi vội chạy tới ngồi xuống", "chiếc ghế đá lạnh ngắt nghỉ chân."]),
            ("L04", "auto_open", 0.50,
             "Đột nhiên nghe tiếng tách nhỏ! Chiếc ô màu đỏ phía sau tự động bung rộng, che kín những hạt mưa đang rơi thẳng xuống đầu tôi.",
             ["Đột nhiên nghe tiếng tách nhỏ!", "Chiếc ô đỏ tự động bung rộng,", "che kín những hạt mưa trên đầu tôi!"]),
            ("L05", "peek_behind", 0.50,
             "Tim tôi thót lại. Tôi từ từ quay người lại nhìn xuống phía sau gầm ghế xem thứ gì vừa kéo chiếc chốt ô.",
             ["Tim tôi thót lại...", "Tôi từ từ quay người nhìn xuống", "phía sau gầm ghế xem ai vừa kéo ô."]),
            ("L06", "twist_dog", 0.55,
             "Tôi vỡ òa ngạc nhiên! Không hề có hồn ma nào cả, mà là một chú chó nhỏ lông vàng ướt sũng đang ngậm chặt sợi dây dù nối với chốt ô.",
             ["Tôi vỡ òa ngạc nhiên!", "Không hề có hồn ma nào cả,", "mà là chú chó nhỏ đang ngậm dây kéo ô!"]),
            ("L07", "old_owner", 0.50,
             "Hóa ra trước đây, một ông lão hay ngồi đợi cháu ở ghế đá này đã dạy chú chó cách kéo dây mở ô mỗi khi trời đổ mưa.",
             ["Hóa ra trước đây, một ông lão", "hay ngồi đợi cháu ở ghế đá này", "đã dạy chú chó cách kéo dây mở ô."]),
            ("L08", "loyal_pup", 0.50,
             "Dù ông lão không còn nữa, đêm mưa nào chú chó nhỏ vẫn chạy ra nép dưới gầm ghế, kiên nhẫn bật ô che cho những người lạ mắc mưa.",
             ["Dù ông lão không còn nữa...", "đêm mưa nào chú chó vẫn ra đây,", "bật ô che cho những người lạ mắc mưa."]),
            ("L09", "boy_hugs", 0.55,
             "Tôi vội cúi xuống bế chú chó ướt lạnh lên ghế ngồi cùng mình dưới tán ô đỏ ấm áp. Đuôi nó vẫy rối rít đầy hạnh phúc.",
             ["Tôi vội bế chú chó ướt lạnh lên ghế", "ngồi cùng mình dưới tán ô đỏ ấm áp.", "Đuôi nó vẫy rối rít đầy hạnh phúc."]),
            ("L10", "ending_cta", 2.10,
             "Tình yêu thương của những người bạn nhỏ đôi khi ấm hơn bất kỳ mái nhà nào. Bạn có muốn ôm chú chó này một cái không?",
             ["Tình thương của người bạn nhỏ", "ấm hơn bất kỳ mái nhà nào...", "Bạn có muốn ôm chú chó này không?"]),
        ],
    },
    {
        "ep": "EP010", "seed": 20270, "key_shift": 2, "sfx_mode": "snow_steam",
        "title_yt": "Ở thị trấn này, có một chiếc ghế đá giữa trời tuyết âm 10 độ nhưng lúc nào cũng ấm nóng... ❄️♨️",
        "title_vi": "Ở thị trấn này, có một chiếc ghế đá giữa trời tuyết âm 10 độ nhưng lúc nào cũng ấm nóng",
        "sched_hint": "2026-12-30T12:30:00Z (19:30 VN ngày 30/12/2026)",
        "tags": "Góc Phố Kỳ Lạ,Ở thị trấn này,ghế đá ấm giữa tuyết,hoạt hình 3D,truyện ngắn bí ẩn,plot twist,chữa lành,mùa đông,voxel animation,Shorts",
        "desc_yt": "Ở thị trấn này, cả công viên bị phủ kín tuyết trắng âm 10 độ — duy chỉ có một chiếc ghế gỗ luôn khô ráo và bốc hơi ấm kỳ lạ! ❄️♨️\nNgười ta đồn bên dưới có ngọn lửa bí ẩn, cho tới khi tôi cúi xuống gầm ghế và phát hiện sự thật ấm lòng! 💛✨\n\nMùa đông lạnh giá thế này, điều gì khiến bạn thấy ấm áp nhất? Comment cho mình biết nhé! 👇\n\nĐăng ký kênh @gocphokylavn để đón xem những câu chuyện kỳ lạ mới lúc 19:30!\n\n#GocPhoKyLa #OThiTranNay #GheDaAmAp #ChuaLanh #HoatHinh3D #TruyenNgan #PlotTwist #Shorts #YouTubeShorts #VoxelAnimation\n",
        "cap_fb": "Giữa trời tuyết âm 10 độ, cả công viên đóng băng hết — trừ duy nhất 1 chiếc ghế gỗ lúc nào cũng ấm nóng kỳ lạ! ❄️♨️\nTôi cúi xuống nhìn dưới gầm ghế và phát hiện bí mật của ông chủ tiệm giặt già phía sau hàng rào 💛✨\n\nĐiều gì khiến mùa đông của bạn ấm áp hơn? Comment bên dưới nhé! 👇\n#GocPhoKyLa #OThiTranNay #GheDaAmAp #ChuaLanh #HoatHinh3D #PlotTwist #ReelsVN\n",
        "lines": [
            ("L01", "hook_bench", 0.45,
             "Ở thị trấn này, mỗi khi trời âm mười độ, cả công viên đều phủ tuyết trắng xóa, duy chỉ có một chiếc ghế gỗ lúc nào cũng khô ráo và ấm nóng.",
             ["Ở thị trấn này, trời âm 10 độ", "cả công viên phủ tuyết trắng xóa...", "trừ một chiếc ghế luôn ấm nóng!"]),
            ("L02", "fire_rumor", 0.45,
             "Hơi ấm bốc lên nhè nhẹ giữa trời đông lạnh cóng. Người ta đồn dưới chiếc ghế ấy giấu một linh hồn lửa kỳ bí.",
             ["Hơi ấm bốc lên giữa trời đông!", "Người ta đồn dưới chiếc ghế ấy", "giấu một linh hồn lửa kỳ bí."]),
            ("L03", "boy_sits", 0.45,
             "Tối đó đi học về tay chân tôi tê cóng. Đánh liều một phen, tôi ngồi thử xuống chiếc ghế gỗ kỳ lạ ấy.",
             ["Tối đó đi học về tay chân tê cóng.", "Đánh liều một phen,", "tôi ngồi thử xuống chiếc ghế lạ ấy."]),
            ("L04", "feels_warm", 0.50,
             "Vừa chạm vào mặt gỗ, một luồng hơi ấm dịu nhẹ lan tỏa khắp sống lưng khiến cái lạnh tan biến ngay tức khắc!",
             ["Vừa chạm vào mặt gỗ,", "một luồng hơi ấm dịu nhẹ lan tỏa,", "cái lạnh tan biến ngay tức khắc!"]),
            ("L05", "look_under", 0.50,
             "Quá tò mò, tôi cúi rạp xuống soi đèn lồng vào gầm ghế. Ngay dưới các thanh gỗ là một đường ống đồng uốn lượn đang tỏa nhiệt!",
             ["Tôi cúi xuống soi đèn vào gầm ghế.", "Dưới thanh gỗ là đường ống đồng", "uốn lượn đang tỏa hơi ấm nhè nhẹ!"]),
            ("L06", "follow_pipe", 0.55,
             "Lần theo đường ống xuyên qua hàng rào gỗ, nó dẫn thẳng tới lò hơi tầng hầm của tiệm giặt cũ ngay sát công viên.",
             ["Lần theo đường ống qua hàng rào,", "nó dẫn thẳng tới lò hơi tầng hầm", "của tiệm giặt cũ ngay sát công viên."]),
            ("L07", "twist_laundry", 0.55,
             "Qua khung cửa sổ sáng đèn, ông chủ tiệm giặt tóc bạc đang mỉm cười vẫy tay chào tôi bên tách trà nóng nghi ngút khói.",
             ["Qua khung cửa sổ sáng đèn,", "ông chủ tiệm giặt tóc bạc mỉm cười", "vẫy tay chào tôi bên tách trà nóng!"]),
            ("L08", "why_pipe", 0.50,
             "Hóa ra ông đã tự tay nối phần hơi ấm dư từ máy sấy ra dưới chiếc ghế, để các cô chú trực đêm và người chờ xe buýt không bị cóng rét.",
             ["Ông nối phần hơi ấm dư từ máy sấy", "ra dưới chiếc ghế công viên,", "để người trực đêm không bị cóng rét."]),
            ("L09", "shared_warmth", 0.55,
             "Ông chưa từng treo biển kể công, chỉ lặng lẽ giữ cho chiếc ghế nhỏ luôn ấm áp suốt bao mùa tuyết rơi.",
             ["Ông chưa từng treo biển kể công,", "chỉ lặng lẽ giữ chiếc ghế nhỏ", "luôn ấm áp suốt bao mùa tuyết rơi."]),
            ("L10", "ending_cta", 2.10,
             "Hơi ấm lớn nhất giữa mùa đông không nằm trong đường ống đồng, mà ở tấm lòng biết nghĩ cho người khác. Hôm nay bạn có thấy ấm lòng không?",
             ["Hơi ấm thật sự nằm ở tấm lòng", "biết nghĩ cho người khác...", "Câu chuyện này có làm bạn ấm lòng không?"]),
        ],
    },
    {
        "ep": "EP011", "seed": 20271, "key_shift": 3, "sfx_mode": "newyear_lantern",
        "title_yt": "Ở góc phố này, cứ đúng đêm Giao thừa lại có trăm chiếc đèn lồng bay lên từ gác mái bỏ trống... 🏮🎆",
        "title_vi": "Ở góc phố này, cứ đúng đêm Giao thừa lại có trăm chiếc đèn lồng bay lên từ gác mái bỏ trống",
        "sched_hint": "2027-01-01T12:30:00Z (19:30 VN ngày 01/01/2027 — Chào Năm Mới!)",
        "tags": "Góc Phố Kỳ Lạ,Ở góc phố này,đèn lồng đêm giao thừa,năm mới,hoạt hình 3D,truyện ngắn cảm động,plot twist,chữa lành,voxel animation,Shorts",
        "desc_yt": "Ở góc phố này, cứ đúng đêm Giao thừa lại có hàng trăm chiếc đèn lồng vàng bay lên từ một căn gác mái bỏ trống! 🏮🎆\nTối Giao thừa năm nay, tôi leo lên cầu thang gỗ gõ cửa gác mái — và người nghệ nhân đặc biệt bên trong khiến cả bầu trời sáng rực yêu thương! ✨💛\n\nĐiều ước đầu năm mới của bạn là gì? Comment gửi lên bầu trời cùng mình nhé! 👇\n\nĐăng ký kênh @gocphokylavn để đón xem những câu chuyện kỳ lạ mới lúc 19:30!\n\n#GocPhoKyLa #OGocPhoNay #DenLongGiaoThua #NamMoi #HoatHinh3D #TruyenNgan #PlotTwist #Shorts #YouTubeShorts #VoxelAnimation\n",
        "cap_fb": "Cứ đúng đêm Giao thừa, hàng trăm chiếc đèn lồng vàng lại bay lên từ căn gác mái tưởng như bỏ trống! 🏮🎆\nTôi leo lên cầu thang gỗ nhìn qua khung cửa — và câu nói của ông lão nghệ nhân mù bên trong khiến ai nghe cũng rưng rưng ✨💛\n\nĐiều ước đầu năm mới của bạn là gì? Comment bên dưới nhé! 👇\n#GocPhoKyLa #OGocPhoNay #DenLongGiaoThua #NamMoi #HoatHinh3D #PlotTwist #ReelsVN\n",
        "lines": [
            ("L01", "hook_attic", 0.45,
             "Ở góc phố này, cứ đúng đêm Giao thừa lại có hàng trăm chiếc đèn lồng vàng rực tự bay lên từ ô cửa sổ của một căn gác mái bỏ trống.",
             ["Ở góc phố này, cứ đêm Giao thừa", "trăm chiếc đèn lồng vàng lại bay lên", "từ một căn gác mái bỏ trống!"]),
            ("L02", "wonder_town", 0.45,
             "Cả thị trấn đứng dưới đường ngước nhìn đầy kinh ngạc. Ai cũng tưởng ngôi nhà cũ ấy đã không còn người ở từ nhiều năm trước.",
             ["Cả thị trấn ngước nhìn kinh ngạc.", "Ai cũng tưởng ngôi nhà cũ ấy", "đã không còn người ở nhiều năm nay."]),
            ("L03", "boy_climbs", 0.45,
             "Đêm Giao thừa năm nay, vì quá tò mò, tôi lén trèo lên chiếc cầu thang gỗ bên hông nhà rồi ghé mắt nhìn qua ô cửa gác mái.",
             ["Đêm nay, vì quá tò mò,", "tôi trèo lên cầu thang gỗ bên hông", "rồi ghé mắt nhìn qua ô cửa gác mái."]),
            ("L04", "lantern_room", 0.50,
             "Trước mắt tôi là một căn phòng ngập tràn ánh nến ấm áp, chất đầy hàng chục chiếc đèn lồng giấy tinh xảo treo lơ lửng.",
             ["Căn phòng ngập tràn ánh nến ấm,", "chất đầy hàng chục chiếc đèn lồng giấy", "tinh xảo treo lơ lửng khắp nơi!"]),
            ("L05", "twist_master", 0.55,
             "Đứng giữa căn phòng là một ông lão đeo kính râm tròn đã mất đi thị lực, đôi bàn tay khéo léo đang buộc từng mảnh giấy nhỏ vào đèn lồng.",
             ["Giữa phòng là một ông lão mù", "đeo kính râm tròn, đôi tay khéo léo", "đang buộc từng mảnh giấy vào đèn lồng!"]),
            ("L06", "wish_basket", 0.50,
             "Hóa ra suốt tháng mười hai, tụi trẻ con trong phố hay lén viết điều ước năm mới thả vào chiếc giỏ mây đặt trước cửa nhà ông.",
             ["Suốt tháng 12, trẻ con trong phố", "hay lén viết điều ước năm mới", "thả vào chiếc giỏ mây trước cửa nhà ông."]),
            ("L07", "master_words", 0.55,
             "Ông khẽ mỉm cười nói: Ta không còn nhìn thấy bầu trời sao nữa, nhưng ta muốn ước mơ của lũ nhỏ được bay thật cao mỗi đêm giao thừa.",
             ["Ông mỉm cười hiền hậu bảo:", "\"Ta không nhìn thấy bầu trời nữa,\"", "\"nhưng muốn ước mơ tụi nhỏ bay thật cao!\""]),
            ("L08", "boy_helps", 0.50,
             "Tôi khẽ bước vào, nhẹ nhàng phụ ông mở rộng cửa sổ rồi cùng ông thả chiếc đèn lồng lớn nhất bay vút lên trời đêm.",
             ["Tôi khẽ bước vào phụ ông mở cửa sổ,", "rồi cùng ông thả chiếc đèn lồng lớn", "bay vút lên bầu trời đêm rực rỡ."]),
            ("L09", "sky_full", 0.55,
             "Cả bầu trời bỗng bừng sáng như một dải ngân hà vàng rực, mang theo hàng trăm lời cầu chúc bình an của cả thị trấn.",
             ["Cả bầu trời bỗng bừng sáng rực rỡ", "như một dải ngân hà vàng ấm,", "chở trăm lời chúc bình an năm mới."]),
            ("L10", "ending_cta", 2.10,
             "Có những người không nhìn thấy ánh sáng, nhưng lại tạo ra ánh sáng cho cả thế giới. Điều ước năm mới của bạn là gì?",
             ["Có người không thấy ánh sáng,", "nhưng lại thắp sáng cho cả thế giới.", "Điều ước năm mới của bạn là gì?"]),
        ],
    },
    {
        "ep": "EP012", "seed": 20272, "key_shift": -2, "sfx_mode": "train_whistle",
        "title_yt": "Ở thị trấn này, ga tàu bỏ hoang 15 năm rồi nhưng đúng 8 giờ tối còi tàu vẫn hú vang... 🚂🌙",
        "title_vi": "Ở thị trấn này, ga tàu bỏ hoang 15 năm rồi nhưng đúng 8 giờ tối còi tàu vẫn hú vang",
        "sched_hint": "2027-01-02T12:30:00Z (19:30 VN ngày 02/01/2027)",
        "tags": "Góc Phố Kỳ Lạ,Ở thị trấn này,ga tàu bỏ hoang,tiếng còi tàu,hoạt hình 3D,truyện ngắn cảm động,plot twist,chữa lành,voxel animation,Shorts",
        "desc_yt": "Ở thị trấn này, ga tàu cổ đã ngừng chạy 15 năm và mọc đầy cỏ dại — nhưng cứ đúng 8 giờ tối, tiếng còi tàu vẫn vang lên giữa màn sương! 🚂🌙\nTối hôm đó tôi lần ra sân ga cũ và bắt gặp một câu chuyện tình yêu tuổi già đẹp đến rơi nước mắt... 💛✨\n\nBạn có tin vào những thói quen nhỏ nhưng giữ trọn cả đời không? Comment chia sẻ nhé! 👇\n\nĐăng ký kênh @gocphokylavn để đón xem những câu chuyện kỳ lạ mới lúc 19:30!\n\n#GocPhoKyLa #OThiTranNay #GaTauBoHoang #TinhYeu #HoatHinh3D #TruyenNgan #PlotTwist #Shorts #YouTubeShorts #VoxelAnimation\n",
        "cap_fb": "Ga tàu cổ đã đóng cửa 15 năm rồi, nhưng cứ đúng 8 giờ tối tiếng còi tàu lại hú vang giữa màn sương... 🚂🌙\nTôi lần ra sân ga xem chuyến tàu ma là gì — hóa ra là câu chuyện tình già đẹp đến rơi nước mắt 💛✨\n\nCâu chuyện này có chạm tới bạn không? Comment bên dưới nhé! 👇\n#GocPhoKyLa #OThiTranNay #GaTauBoHoang #TinhYeu #HoatHinh3D #PlotTwist #ReelsVN\n",
        "lines": [
            ("L01", "hook_station", 0.45,
             "Ở thị trấn này, có một nhà ga cũ đã ngừng chạy suốt mười lăm năm, đường ray rỉ sét mọc đầy cỏ dại.",
             ["Ở thị trấn này,", "có nhà ga cũ bỏ hoang 15 năm,", "đường ray rỉ sét mọc đầy cỏ dại."]),
            ("L02", "ghost_whistle", 0.45,
             "Vậy mà cứ đúng tám giờ tối mỗi ngày, một tiếng còi tàu vang dội lại ngân lên giữa màn sương mù. Ai cũng đồn đó là chuyến tàu ma.",
             ["Vậy mà cứ đúng 8 giờ tối mỗi ngày,", "tiếng còi tàu lại hú vang giữa sương!", "Ai cũng đồn đó là chuyến tàu ma."]),
            ("L03", "boy_platform", 0.45,
             "Tối hôm đó gần đến tám giờ, tôi cầm đèn lồng bước dọc theo đường ray cũ, lặng lẽ tiến về phía sân ga mờ sương.",
             ["Tối đó gần 8 giờ, tôi cầm đèn lồng", "bước dọc theo đường ray cũ,", "tiến về phía sân ga chìm trong sương."]),
            ("L04", "green_signal", 0.50,
             "Đột nhiên một ánh đèn tín hiệu màu xanh lục lóe sáng ở cuối sân ga! Ngay sau đó, tiếng còi đồng vang vọng khắp thung lũng.",
             ["Ánh đèn tín hiệu xanh lục lóe sáng!", "Ngay sau đó, tiếng còi đồng", "vang vọng khắp cả thung lũng đêm!"]),
            ("L05", "twist_master", 0.55,
             "Bước lại gần, tôi sững người! Không hề có đoàn tàu ma nào cả — chỉ có bác trưởng ga già mặc đồng phục cũ đang tự thổi chiếc còi đồng.",
             ["Không hề có đoàn tàu ma nào cả!", "Chỉ có bác trưởng ga già tóc bạc", "đang tự tay thổi chiếc còi đồng cũ!"]),
            ("L06", "hill_cottage", 0.55,
             "Bác khẽ chỉ tay lên căn nhà nhỏ trên sườn đồi phía xa, nơi một ô cửa sổ vàng ấm vừa sáng đèn vẫy lại.",
             ["Bác chỉ lên căn nhà trên sườn đồi,", "nơi một ô cửa sổ vàng ấm", "vừa bật sáng như lời hồi đáp."]),
            ("L07", "wife_story", 0.55,
             "Hóa ra vợ bác tuổi cao đã dần quên hết mọi chuyện. Nhưng mỗi tối đúng tám giờ, chỉ cần nghe tiếng còi tàu quen thuộc ngày trẻ, bà mới yên tâm đi ngủ.",
             ["Vợ bác tuổi cao dần quên mọi chuyện.", "Nhưng cứ nghe tiếng còi tàu 8 giờ tối,", "bà lại mỉm cười yên tâm đi ngủ."]),
            ("L08", "promise_kept", 0.50,
             "Mười lăm năm nhà ga đóng cửa cũng là mười lăm năm bác đều đặn ra sân ga thổi còi, giữ nguyên nhịp thời gian bình yên cho vợ mình.",
             ["15 năm nhà ga ngừng chạy,", "bác vẫn đều đặn ra thổi còi mỗi tối,", "giữ bình yên cho người vợ già."]),
            ("L09", "boy_salutes", 0.55,
             "Dưới ánh đèn vàng sân ga vắng, bác trưởng ga khẽ vẫy chiếc đèn xanh về phía ngọn đồi với nụ cười hạnh phúc nhất.",
             ["Bác trưởng ga khẽ vẫy đèn xanh", "về phía ngọn đồi trong sương đêm", "với nụ cười dịu dàng và hạnh phúc."]),
            ("L10", "ending_cta", 2.10,
             "Đoàn tàu có thể ngừng chạy, nhưng lời hứa yêu thương thì không bao giờ lỗi hẹn. Bạn có cảm động trước tình yêu của hai ông bà không?",
             ["Đoàn tàu có thể ngừng chạy,", "nhưng tình yêu thì không lỗi hẹn.", "Câu chuyện này có làm bạn xúc động không?"]),
        ],
    },
    {
        "ep": "EP013", "seed": 20273, "key_shift": 5, "sfx_mode": "clock_tick",
        "title_yt": "Ở góc phố này, có một tiệm đồng hồ mà mọi chiếc đồng hồ đều chạy chậm đúng 5 phút... 🕰️✨",
        "title_vi": "Ở góc phố này, có một tiệm đồng hồ mà mọi chiếc đồng hồ đều chạy chậm đúng 5 phút",
        "sched_hint": "2027-01-04T12:30:00Z (19:30 VN ngày 04/01/2027)",
        "tags": "Góc Phố Kỳ Lạ,Ở góc phố này,tiệm đồng hồ chạy chậm 5 phút,chữa lành,hoạt hình 3D,truyện ngắn ý nghĩa,plot twist,voxel animation,Shorts",
        "desc_yt": "Ở góc phố này, có một tiệm đồng hồ cổ kỳ lạ — cả chục chiếc đồng hồ bên trong đều cố tình chạy chậm đúng 5 phút! 🕰️✨\nAi cũng cười ông chủ lẩm cẩm, cho tới khi tôi chạy hớt hải ngang qua và nghe câu giải thích sâu sắc đến lặng người... 💛\n\nBạn có đang sống quá vội và cần chậm lại 5 phút hôm nay không? Comment nhé! 👇\n\nĐăng ký kênh @gocphokylavn để đón xem những câu chuyện kỳ lạ mới lúc 19:30!\n\n#GocPhoKyLa #OGocPhoNay #TiemDongHo #ChuaLanh #HoatHinh3D #TruyenNgan #PlotTwist #Shorts #YouTubeShorts #VoxelAnimation\n",
        "cap_fb": "Tiệm đồng hồ cổ ở góc phố có hàng chục chiếc đồng hồ — nhưng chiếc nào cũng cố tình chạy chậm đúng 5 phút! 🕰️✨\nTôi bước vào hỏi ông chủ già và nhận lại một bài học dịu dàng khiến ai nghe cũng thấy nhẹ lòng 💛\n\nHôm nay bạn có đang sống quá vội không? Comment bên dưới nhé! 👇\n#GocPhoKyLa #OGocPhoNay #TiemDongHo #ChuaLanh #HoatHinh3D #PlotTwist #ReelsVN\n",
        "lines": [
            ("L01", "hook_clockshop", 0.45,
             "Ở góc phố này, có một tiệm đồng hồ cổ vô cùng kỳ lạ: cả chục chiếc đồng hồ treo trong tủ kính đều chạy chậm đúng năm phút.",
             ["Ở góc phố này,", "có tiệm đồng hồ vô cùng kỳ lạ:", "chiếc nào cũng chạy chậm đúng 5 phút!"]),
            ("L02", "town_laughs", 0.45,
             "Người đi đường cứ nghĩ ông thợ sửa đồng hồ già đã lẩm cẩm nên mới chỉnh sai giờ suốt nhiều năm liền.",
             ["Người đi đường cứ tưởng ông lão", "đã già cả lẩm cẩm", "nên chỉnh sai giờ suốt nhiều năm liền."]),
            ("L03", "boy_rushing", 0.45,
             "Chiều hôm đó tôi chạy hớt hải ngoài phố vì sợ muộn buổi thi đàn, thở dốc đến mức chỉ muốn bật khóc.",
             ["Chiều đó tôi chạy hớt hải ngoài phố", "vì sợ muộn giờ, thở dốc mệt lả", "đến mức chỉ muốn bật khóc."]),
            ("L04", "sees_clocks", 0.50,
             "Ngang qua tiệm đồng hồ, tôi liếc vội vào mặt kính: vẫn còn dư năm phút! Tôi bất giác khựng lại, hít một hơi thật sâu lấy lại bình tĩnh.",
             ["Ngang tiệm đồng hồ, tôi liếc vào:", "Vẫn còn dư 5 phút!", "Tôi bất giác khựng lại thở phào."]),
            ("L05", "steps_inside", 0.50,
             "Sau buổi thi suôn sẻ, tối đó tôi quay lại đẩy cửa tiệm bước vào, tò mò hỏi ông chủ vì sao đồng hồ nào cũng chậm năm phút.",
             ["Tối đó tôi quay lại đẩy cửa tiệm,", "tò mò hỏi ông lão sửa đồng hồ", "vì sao chiếc nào cũng chậm 5 phút."]),
            ("L06", "twist_clockmaker", 0.55,
             "Ông lão nâng chiếc kính lúp lên, mỉm cười hiền hậu: Thế giới ngoài kia vội vã lắm cháu ạ, ai cũng sợ mình bị trễ một nhịp.",
             ["Ông lão nâng kính lúp mỉm cười:", "\"Thế giới ngoài kia vội vã lắm,\"", "\"ai cũng sợ mình bị trễ một nhịp.\""]),
            ("L07", "five_minutes", 0.55,
             "Ta cố tình chỉnh chậm năm phút để bất kỳ ai đang chạy ngược xuôi nhìn vào cũng có thêm vài giây thở phào, bớt hoảng loạn một chút.",
             ["\"Ta chỉnh chậm 5 phút để ai đi ngang\"", "\"nhìn vào cũng có thêm vài giây thở phào,\"", "\"bớt sợ mình bị bỏ lại phía sau.\""]),
            ("L08", "golden_gears", 0.50,
             "Trong tiếng tích tắc đều đặn dịu êm dưới ánh đèn vàng, những bánh răng đồng quay chầm chậm như đang ôm lấy tâm hồn mệt mỏi.",
             ["Giữa tiếng tích tắc êm đềm,", "những bánh răng đồng quay chầm chậm", "như vỗ về tâm hồn đang mệt mỏi."]),
            ("L09", "boy_grateful", 0.55,
             "Tôi cúi chào cảm ơn ông rồi bước ra phố. Lần đầu tiên tôi nhận ra đi chậm lại một chút, con phố đêm đẹp đến nhường nào.",
             ["Tôi cảm ơn ông rồi bước ra phố.", "Lần đầu tiên tôi nhận ra đi chậm lại,", "con phố đêm đẹp đến nhường nào."]),
            ("L10", "ending_cta", 2.10,
             "Đôi khi chậm lại năm phút không làm bạn thua kém ai, mà giúp bạn không đánh rơi chính mình. Bạn có đang chạy quá vội không?",
             ["Chậm lại 5 phút giúp bạn", "không đánh rơi chính mình...", "Dạo này bạn có đang sống quá vội không?"]),
        ],
    },
    {
        "ep": "EP014", "seed": 20274, "key_shift": -1, "sfx_mode": "piano_cat",
        "title_yt": "Ở con hẻm này, cây đàn piano cũ bỏ ngoài trời cứ 10 giờ tối lại tự phát ra tiếng nhạc... 🎹🐱",
        "title_vi": "Ở con hẻm này, cây đàn piano cũ bỏ ngoài trời cứ 10 giờ tối lại tự phát ra tiếng nhạc",
        "sched_hint": "2027-01-05T12:30:00Z (19:30 VN ngày 05/01/2027)",
        "tags": "Góc Phố Kỳ Lạ,Ở con hẻm này,đàn piano tự chơi,chú mèo dễ thương,hoạt hình 3D,truyện ngắn bí ẩn,plot twist,chữa lành,voxel animation,Shorts",
        "desc_yt": "Ở con hẻm này, dưới mái hiên cũ có một cây đàn piano bỏ không — nhưng cứ đúng 10 giờ tối, những nốt nhạc êm dịu lại tự vang lên mà ghế đàn trống trơn! 🎹🐱\nTối hôm đó tôi rón rén bước vào sân và bắt gặp vị nghệ sĩ tí hon đáng yêu nhất thế giới! 💛✨\n\nBạn có đoán ra 'vị nghệ sĩ' 10 giờ đêm này trước khi cú lật xuất hiện không? Comment nhé! 👇\n\nĐăng ký kênh @gocphokylavn để đón xem những câu chuyện kỳ lạ mới lúc 19:30!\n\n#GocPhoKyLa #OConHemNay #DanPianoNgoaiTroi #MeoCon #HoatHinh3D #TruyenNgan #PlotTwist #Shorts #YouTubeShorts #VoxelAnimation\n",
        "cap_fb": "Cây đàn piano cũ bỏ ngoài sân cứ đúng 10 giờ tối lại tự vang tiếng nhạc, mà ghế đàn hoàn toàn trống trơn! 🎹🐱\nTôi rón rén bước tới kiểm tra — và vị 'nghệ sĩ' nhỏ bé trên phím đàn cùng cô bé trên ban công tầng 2 đáng yêu muốn xỉu 💛✨\n\nBạn có đoán ra cú lật này không? Comment bên dưới nhé! 👇\n#GocPhoKyLa #OConHemNay #DanPianoNgoaiTroi #MeoCon #HoatHinh3D #PlotTwist #ReelsVN\n",
        "lines": [
            ("L01", "hook_piano", 0.45,
             "Ở con hẻm này, dưới giàn dây leo có một cây đàn piano cũ bỏ không, nhưng cứ đúng mười giờ tối nó lại tự vang lên tiếng nhạc.",
             ["Ở con hẻm này, có cây đàn piano cũ", "bỏ ngoài sân, nhưng cứ 10 giờ tối", "nó lại tự vang lên tiếng nhạc!"]),
            ("L02", "empty_stool", 0.45,
             "Người đi ngang nhìn từ xa thấy chiếc ghế đàn hoàn toàn trống trơn, ai cũng dựng tóc gáy đồn là cây đàn bị ma ám.",
             ["Nhìn từ xa ghế đàn trống trơn,", "ai đi ngang cũng dựng tóc gáy", "đồn rằng cây đàn bị ma ám!"]),
            ("L03", "boy_creeps", 0.45,
             "Đúng mười giờ tối hôm đó, nghe những nốt nhạc leng keng vang lên giữa sân vắng, tôi rón rén xách đèn lồng tiến lại gần.",
             ["Đúng 10 giờ tối, nghe tiếng đàn vang,", "tôi rón rén xách đèn lồng", "tiến lại gần mái hiên vắng."]),
            ("L04", "keys_move", 0.50,
             "Quả nhiên chiếc ghế đàn chẳng có ai ngồi! Nhưng những phím đàn trắng đen vẫn đang tự nhấn xuống từng nốt nhẹ nhàng.",
             ["Chiếc ghế đàn chẳng có ai ngồi!", "Nhưng các phím trắng đen", "vẫn nhấn xuống từng nốt nhẹ nhàng!"]),
            ("L05", "twist_cat", 0.55,
             "Tôi giơ cao đèn lồng soi lên nắp phím rồi bật cười thành tiếng! Nghệ sĩ đang chơi đàn là một chú mèo mướp đen trắng nhỏ xíu!",
             ["Tôi soi đèn lên nắp phím rồi bật cười!", "Nghệ sĩ đang chơi đàn hóa ra là", "một chú mèo đen trắng nhỏ xíu!"]),
            ("L06", "balcony_girl", 0.55,
             "Đúng lúc đó, tiếng cười khúc khích vang từ trên cao. Trên ban công tầng hai sáng đèn, một cô bé đang vẫy tay đầy vui sướng.",
             ["Tiếng cười khúc khích vang từ trên cao!", "Trên ban công tầng hai sáng đèn,", "một cô bé đang vẫy tay vui sướng."]),
            ("L07", "bedtime_song", 0.50,
             "Hóa ra cô bé phải ở nhà dưỡng bệnh, đêm nào cũng khó ngủ. Chú mèo nhỏ cứ đúng mười giờ lại nhảy lên phím đàn gõ vài nốt gọi cô bé ra cười.",
             ["Cô bé đang dưỡng bệnh rất khó ngủ.", "Chú mèo nhỏ cứ đúng 10 giờ tối", "lại nhảy lên phím đàn dỗ cô bé vui."]),
            ("L08", "play_together", 0.55,
             "Thấy vậy, tôi khẽ ngồi xuống chiếc ghế gỗ, đánh một giai điệu ru ngủ êm ái thật sự trong khi chú mèo nhỏ ngồi gù gù ngay bên cạnh.",
             ["Tôi khẽ ngồi xuống ghế đàn,", "đánh tặng một bản nhạc ru êm ái,", "chú mèo ngồi gù gù ngay bên cạnh."]),
            ("L09", "warm_applause", 0.50,
             "Cô bé trên ban công vỗ tay rạng rỡ, cả con hẻm nhỏ bỗng tràn ngập giai điệu ngọt ngào ấm áp giữa ánh trăng.",
             ["Cô bé trên ban công vỗ tay rạng rỡ,", "con hẻm nhỏ bỗng tràn ngập", "giai điệu ngọt ngào dưới ánh trăng."]),
            ("L10", "ending_cta", 2.10,
             "Đôi khi những điều ta tưởng đáng sợ nhất lại đang giấu một phép màu cực kỳ dễ thương. Bạn có muốn nghe chú mèo này chơi đàn không?",
             ["Điều ta tưởng đáng sợ nhất", "lại giấu phép màu cực dễ thương!", "Bạn có muốn nghe chú mèo chơi đàn không?"]),
        ],
    },
    {
        "ep": "EP015", "seed": 20275, "key_shift": 4, "sfx_mode": "bookshop_coins",
        "title_yt": "Ở góc phố này, có một hiệu sách cũ không dán giá — khách muốn trả bao nhiêu cũng được... 📚🪙",
        "title_vi": "Ở góc phố này, có một hiệu sách cũ không dán giá, khách muốn trả bao nhiêu cũng được",
        "sched_hint": "2027-01-07T12:30:00Z (19:30 VN ngày 07/01/2027)",
        "tags": "Góc Phố Kỳ Lạ,Ở góc phố này,hiệu sách không dán giá,tử tế,hoạt hình 3D,truyện ngắn cảm động,plot twist,chữa lành,voxel animation,Shorts",
        "desc_yt": "Ở góc phố này, có một hiệu sách cổ treo tấm bảng kỳ lạ: KHÔNG DÁN GIÁ — TRẢ TÙY TÂM! 📚🪙\nAi cũng nghĩ tiệm sẽ phá sản sau một tuần, cho tới khi tôi mang đúng một đồng xu nhỏ bước vào và nhìn thấy chiếc lọ thủy tinh sáng lấp lánh trên quầy! 💛✨\n\nNếu ghé hiệu sách ấy, bạn sẽ chọn cuốn sách nào và góp vào chiếc lọ chứ? Comment nhé! 👇\n\nĐăng ký kênh @gocphokylavn để đón xem những câu chuyện kỳ lạ mới lúc 19:30!\n\n#GocPhoKyLa #OGocPhoNay #HieuSachKhongGia #SuTuTe #HoatHinh3D #TruyenNgan #PlotTwist #Shorts #YouTubeShorts #VoxelAnimation\n",
        "cap_fb": "Hiệu sách cổ ở cuối phố không hề dán giá tiền — treo biển trả bao nhiêu cũng được! 📚🪙\nAi cũng nghĩ cô chủ sẽ lỗ sập tiệm, nhưng chiếc lọ thủy tinh trên quầy thu ngân lại ẩn chứa một vòng tròn tử tế tuyệt đẹp 💛✨\n\nBạn nghĩ sao về cách bán sách đặc biệt này? Comment bên dưới nhé! 👇\n#GocPhoKyLa #OGocPhoNay #HieuSachKhongGia #SuTuTe #HoatHinh3D #PlotTwist #ReelsVN\n",
        "lines": [
            ("L01", "hook_bookshop", 0.45,
             "Ở góc phố này, có một hiệu sách cũ cực kỳ kỳ lạ: chẳng có cuốn sách nào dán giá tiền, ngoài cửa chỉ treo tấm bảng Trả Tùy Tâm.",
             ["Ở góc phố này, có hiệu sách kỳ lạ:", "chẳng cuốn nào dán giá tiền,", "chỉ treo bảng \"Trả Tùy Tâm\"!"]),
            ("L02", "skeptic_town", 0.45,
             "Ai đi ngang cũng lắc đầu nghĩ rằng làm ăn kiểu này chẳng mấy chốc hiệu sách sẽ lỗ vốn rồi phải đóng cửa thôi.",
             ["Ai đi ngang cũng lắc đầu bảo", "bán kiểu này chẳng mấy chốc", "hiệu sách sẽ lỗ vốn đóng cửa thôi."]),
            ("L03", "boy_one_coin", 0.45,
             "Tối hôm đó, trong túi tôi chỉ còn đúng một đồng xu lẻ. Ngại ngùng mãi, tôi mới dám đẩy cửa bước vào tìm cuốn truyện tranh mình thích.",
             ["Trong túi tôi chỉ còn đúng 1 đồng xu.", "Ngại ngùng mãi, tôi mới bước vào", "tìm cuốn truyện mình yêu thích."]),
            ("L04", "warm_shelves", 0.50,
             "Bên trong thơm lừng mùi giấy cũ và ánh đèn vàng ấm áp. Tôi ôm cuốn sách bìa đỏ bước tới quầy, mặt đỏ bừng chìa đồng xu nhỏ.",
             ["Tiệm thơm mùi giấy cũ dưới đèn vàng.", "Tôi ôm cuốn sách bước tới quầy,", "ngượng ngùng chìa đồng xu nhỏ ra."]),
            ("L05", "twist_jar", 0.55,
             "Cô chủ tiệm đeo kính mỉm cười thật tươi, gói cuốn sách cẩn thận rồi thả đồng xu của tôi vào một chiếc lọ thủy tinh lớn đầy ắp tiền lẻ.",
             ["Cô chủ tiệm mỉm cười thật tươi,", "gói sách cẩn thận rồi thả đồng xu", "vào chiếc lọ thủy tinh đầy ắp tiền!"]),
            ("L06", "kind_circle", 0.55,
             "Cô bảo: Nhiều người đi làm ghé đây mua sách hay cố tình bỏ thừa tiền vào chiếc lọ này lắm cháu ạ.",
             ["Cô chủ dịu dàng kể:", "\"Nhiều cô chú mua sách hay cố tình\"", "\"bỏ thừa tiền vào chiếc lọ này lắm.\""]),
            ("L07", "why_no_price", 0.55,
             "Hóa ra tiệm không ghi giá để những bạn nhỏ chỉ có một đồng xu vẫn được đường hoàng mua cuốn sách mình mơ ước mà không phải thấy tủi thân.",
             ["Tiệm không ghi giá để bạn nhỏ", "chỉ có 1 đồng xu vẫn mua được sách", "mà không bao giờ phải tủi thân!"]),
            ("L08", "generous_man", 0.50,
             "Ngay sau lưng tôi, một chú khách mỉm cười lấy một quyển sách mỏng, rồi lặng lẽ thả hẳn một tờ tiền lớn vào chiếc lọ sáng lấp lánh.",
             ["Ngay sau lưng tôi, một vị khách", "chỉ lấy một cuốn sách mỏng,", "rồi lặng lẽ thả tờ tiền lớn vào lọ."]),
            ("L09", "boy_hugs_book", 0.55,
             "Tôi ôm chặt cuốn sách đỏ bước ra con phố đêm, lòng tự nhủ lớn lên nhất định sẽ quay lại góp thêm thật nhiều vào chiếc lọ ấy.",
             ["Tôi ôm chặt cuốn sách bước ra phố,", "tự nhủ lớn lên nhất định quay lại", "góp thêm thật nhiều vào chiếc lọ ấy."]),
            ("L10", "ending_cta", 2.10,
             "Sự tử tế khi được trao đi đúng cách sẽ tự biết cách quay trở lại nhân đôi. Bạn có muốn ghé hiệu sách kỳ lạ này một lần không?",
             ["Sự tử tế trao đi đúng cách", "sẽ tự quay lại nhân đôi...", "Bạn có muốn ghé hiệu sách này không?"]),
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
    h, m, s = int(sec // 3600), int((sec % 3600) // 60), sec % 60
    return f"{h}:{m:02d}:{s:05.2f}"


def wrap_chunk(txt: str, max_len: int = 35) -> str:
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

    # Tailored Story SFX
    t_all = clock(dur)
    fade_amb = np.clip(t_all / 1.0, 0, 1) * np.clip((dur - t_all) / 2.0, 0, 1)
    t_twist = timeline[4]["t_start"] if sfx_mode in ("newyear_lantern","train_whistle","piano_cat","bookshop_coins") else timeline[5]["t_start"]

    if sfx_mode == "rain_dog":
        add(sfx, 0.0, noise(dur, 700, 4800) * 0.013 * fade_amb, -0.45)
        add(sfx, 0.0, noise(dur, 850, 5200) * 0.013 * fade_amb, 0.45)
        # Umbrella pop-open snap at L04
        t4 = timeline[3]["t_start"] + 0.6
        t_u = clock(0.28)
        add(sfx, t4, (noise(0.28, 800, 4200) * 0.6 + np.sin(2*pi*420*t_u)*0.4) * env(t_u, 0.004, 0.06, 0.03) * 0.045, 0.0)
        # Cute puppy happy yip at twist L06
        for dy in (0.6, 1.05):
            tp = clock(0.14)
            fr = 620 + 260 * np.sin(pi * tp / 0.14)
            add(sfx, timeline[5]["t_start"] + dy, np.sin(2*pi*np.cumsum(fr)/R) * env(tp, 0.01, 0.04, 0.02) * 0.028, 0.1)
    elif sfx_mode == "snow_steam":
        add(sfx, 0.0, noise(dur, 180, 760) * 0.009 * fade_amb, -0.45)
        add(sfx, 0.0, noise(dur, 210, 820) * 0.009 * fade_amb, 0.45)
        # Soft warm steam hiss at L04 & L05
        for ts in (timeline[3]["t_start"] + 0.4, timeline[4]["t_start"] + 1.2):
            th = clock(1.6)
            add(sfx, ts, noise(1.6, 1600, 5400) * env(th, 0.15, 0.65, 0.25) * 0.018, 0.0)
    elif sfx_mode == "newyear_lantern":
        add(sfx, 0.0, noise(dur, 140, 580) * 0.007 * fade_amb, -0.45)
        # Distant festive firework crackle & warm chime at L01 & L09
        for ts in (2.2, timeline[8]["t_start"] + 0.5, timeline[8]["t_start"] + 1.8):
            tf = clock(0.75)
            add(sfx, ts, noise(0.75, 180, 1400) * env(tf, 0.01, 0.22, 0.12) * 0.032, -0.2)
    elif sfx_mode == "train_whistle":
        add(sfx, 0.0, noise(dur, 140, 560) * 0.008 * fade_amb, -0.45)
        # Authentic melancholic warm brass train whistle chord (F#4 + A4 + C#5) at L02, L04, L09!
        for ts, amp_w in ((timeline[1]["t_start"] + 1.5, 0.024), (timeline[3]["t_start"] + 1.5, 0.038), (timeline[8]["t_start"] + 0.5, 0.026)):
            tw = clock(1.9)
            wh = (0.48*np.sin(2*pi*370*tw) + 0.34*np.sin(2*pi*440*tw) + 0.24*np.sin(2*pi*554*tw)) * np.clip(tw/0.16, 0, 1) * np.clip((1.9-tw)/0.45, 0, 1)
            add(sfx, ts, wh * amp_w, 0.12)
    elif sfx_mode == "clock_tick":
        # Gentle rhythmic antique clock ticking throughout!
        for idx, ts in enumerate(np.arange(0.5, dur - 2.0, 0.5)):
            tk = clock(0.05)
            fr = 1650 if idx % 2 == 0 else 1320
            add(sfx, ts, (0.6*np.sin(2*pi*fr*tk) + 0.4*noise(0.05, 1800, 5400)) * env(tk, 0.001, 0.009, 0.005) * 0.018, (-0.15 if idx%2==0 else 0.15))
    elif sfx_mode == "piano_cat":
        add(sfx, 0.0, noise(dur, 150, 600) * 0.006 * fade_amb, -0.45)
        # Playful single-key high piano plinks as tuxedo cat hops on keys at L04 & L05!
        for idx, mn in enumerate((76, 79, 81, 79, 84, 83)):
            piano(timeline[3]["t_start"] + 1.2 + idx * 0.42, mn + 12, amp=0.044, dec=0.75, pan=(-0.2 + idx * 0.08))
    elif sfx_mode == "bookshop_coins":
        add(sfx, 0.0, noise(dur, 150, 580) * 0.006 * fade_amb, -0.45)
        # Brass shop door bell at L03 + sparkling coin clink into glass jar at L05 & L08!
        for idx, n in enumerate((84, 88, 91)): bell(timeline[2]["t_start"] + 2.2 + idx * 0.07, n, amp=0.026, dec=0.9, pan=0.15, buf=sfx)
        for ts in (timeline[4]["t_start"] + 2.6, timeline[7]["t_start"] + 2.4):
            for idx, n in enumerate((96, 103)): bell(ts + idx * 0.08, n, amp=0.028, dec=0.6, pan=0.0, buf=sfx)

    # Warm sparkle reveal arpeggio at the heart of every twist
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
    print(f"Loading Piper voice once for EP009-EP015: {MODEL_PATH.name}", flush=True)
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

    print("\n=== ALL 7 AUDIO/SUB/META PACKAGES COMPLETE ===")
    print(json.dumps(summary, indent=2))


if __name__ == "__main__":
    main()
