#pragma once
#include <cstdint>
std::uint32_t fixture_mock_reg(unsigned reg);
#define REG_GET_BIT(reg,mask) (fixture_mock_reg(reg)&(mask))
#define REG_GET_FIELD(reg,field) ((fixture_mock_reg(reg)&field##_M)>>field##_S)
