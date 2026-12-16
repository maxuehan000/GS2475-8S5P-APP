/*****************************************************************************
* Copyright(c) QCG, 2025. All rights reserved.
*
* QCG [R13] Source Code Reference Design
* File: lut_therm.h
*
* This Source Code Reference Design for QCG [R13] access
* ("Reference Design") is solely for the use of PRODUCT INTEGRATION REFERENCE ONLY,
* and contains confidential and privileged information of QCG International
* Limited. QCG shall have no liability to any PARTY FOR THE RELIABILITY,
* SERVICEABILITY FOR THE RESULT OF PRODUCT INTEGRATION, or results from: (i) any
* modification or attempted modification of the Reference Design by any party, or
* (ii) the combination, operation or use of the Reference Design with non-QCG
* Reference Design. Use of the Reference Design is at user's discretion to qualify
* the final work result.
*****************************************************************************/

#ifndef _KC61304H_THERMAL_TABLE_H_
#define _KC61304H_THERMAL_TABLE_H_

/*****************************************************************************
 * #include section
 * add #include here
 *****************************************************************************/

typedef struct tag_one_latitude_data
{
	int32_t x;
	int32_t y;
} one_latitude_data_t;

//This table is built with 0.1C and resistor( R )table
// The resistor R at 25'C is 10K ohm.
#if 0
#define TEMPERATURE_DATA_NUM   25
one_latitude_data_t			temp_data_table[TEMPERATURE_DATA_NUM] =
{
    {1268,    900}, {1452,   850}, {1668,   800},
    {1924,   750}, {2227,   700}, {2586,   650},
    {3014,   600}, {3535,   550}, {4160,   500},
    {4916,   450}, {5833,   400}, {6947,   350},
    {8314,   300}, {10000,  250}, {12080,  200},
    {14673,  150}, {17925,  100}, {22021,   50},
    {27218,   0}, {33892,  -50}, {42506, -100},
    {53649, -150}, {68236, -200},	{87558, -250},
    {113347, -300},

};
#endif
// SNS103B23435FE1L030E
#define TEMPERATURE_DATA_NUM			30

one_latitude_data_t temp_data_table[TEMPERATURE_DATA_NUM] =
{
    {862,   1050}, {977,   1000}, {1111,    950}, {1268,    900}, {1451,    850},
    {1667,   800}, {1921,   750}, {2222,    700}, {2580,    650}, {3007,    600},
    {3520,   550}, {4160,   500}, {4888,    450}, {5801,    400}, {6918,    350},
    {8295,   300}, {10000,  250}, {12119,   200}, {14709,   150}, {18105,   100},
    {22314,   50}, {27655,    0}, {34561,   -50}, {43486,  -100}, {55150,  -150},
    {70511, -200}, {91103, -250}, {118450, -300}, {155758, -350}, {206449, -400},
};

#endif

