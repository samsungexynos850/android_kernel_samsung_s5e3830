# SPDX-License-Identifier: GPL-2.0

dtbo-y += a13/a13_eur_open_w00_r00.dtbo
dtbo-y += a13/a13_eur_open_w00_r06.dtbo

dtbo-y += a14/a14_eur_open_w00_r00.dtbo
dtbo-y += a14/a14_eur_open_w00_r01.dtbo
dtbo-y += a14/a14_eur_open_w00_r02.dtbo
dtbo-y += a14/a14_eur_open_w00_r03.dtbo
dtbo-y += a14/a14_eur_open_w00_r04.dtbo

dtbo-y += a14/a14_sea_open_w00_r00.dtbo
dtbo-y += a14/a14_sea_open_w00_r01.dtbo
dtbo-y += a14/a14_sea_open_w00_r02.dtbo
dtbo-y += a14/a14_sea_open_w00_r03.dtbo
dtbo-y += a14/a14_sea_open_w00_r04.dtbo

dtbo-y += a21s/a21s_eur_open_w00_r00.dtbo
dtbo-y += a21s/a21s_eur_open_w00_r01.dtbo
dtbo-y += a21s/a21s_eur_open_w00_r02.dtbo
dtbo-y += a21s/a21s_eur_open_w00_r03.dtbo
dtbo-y += a21s/a21s_eur_open_w00_r06.dtbo

targets += dtbs
DTBO_LIST  := $(dtbo-y)
always-y  := $(DTBO_LIST)

dtbs: $(addprefix $(obj)/, $(DTBO_LIST))

clean-files := *.dtbo*
