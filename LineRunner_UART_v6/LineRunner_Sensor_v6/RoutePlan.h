#pragma once
// Lo trinh sa hinh Vong 1 (dung khi "Uu tien tai giao lo" = 4 - Theo lo trinh).
// Moi ky tu ap dung cho giao lo KE TIEP co >= 2 lua chon (T, +, nhanh). Goc vuong 1 lua chon tu re, KHONG tieu thu.
//  L = re trai, R = re phai, S = di thang, F = dung o giao lo ke tiep bat ky (ke ca goc vuong) = ve dich.
//  E (v6.13) = dung o giao lo ke tiep co >= 2 loi (goc vuong van tu re, khong dung) -> roi LUI bam line ve dich (HomeReverse.h).
// Xuat phat o duoi giao lo giua-day, dau xe huong len. 13 doan x 150 cm = 19,5 m, qua du 8 doan co rac do:
//  1 R  giao lo giua-day (+)          -> sang phai doc canh day       [rac do canh day phai]
//     goc duoi-phai tu re trai
//  2 S  giao lo giua-canh-phai (nhanh) -> di thang len                 [rac do canh phai duoi, tren]
//     goc tren-phai tu re trai
//  3 L  giao lo giua-tren (+)          -> re trai xuong truc doc        [rac do truc doc tren]
//  4 R  giao lo trung tam (+)          -> re phai sang trai sa hinh     [rac do truc ngang trai]
//  5 L  giao lo giua-canh-trai (T)     -> re trai xuong canh trai
//     goc duoi-trai tu re trai
//  6 L  giao lo giua-day (+)           -> re trai len truc doc          [rac do canh day trai]
//  7 R  giao lo trung tam (+)          -> re phai sang phai             [rac do truc ngang phai]
//  8 L  giao lo giua-canh-phai (T)     -> re trai len canh phai
//     goc tren-phai tu re trai
//  9 S  giao lo giua-tren (+)          -> di thang sang trai            [rac do canh tren trai]
//  (cu) F goc tren-trai = DICH: chay them finishMs roi dung.
//  v6.13: goc tren-trai TU RE TRAI, xuong het canh trai phia tren (doan duy nhat chua di), toi giao lo giua-canh-trai (T):
//  E    dung (chay them finishMs), roi LUI bam line len, qua goc tren-trai, ra khoi line = hoan thanh.
//  Muon nhu cu (dung o goc tren-trai): doi chu E cuoi thanh F.
constexpr char ROUTE_PLAN[]="RSLRLLRLSE";
