#pragma once
#include <cstddef>
#include <Windows.h>
void Meldra_Dx11_SetShaders(const void *, std::size_t, const void *, std::size_t);
HRESULT Meldra_Dx11_LastError();
const char *Meldra_Dx11_LastStage();
void Meldra_Dx12_SetShaders(const void *, std::size_t, const void *, std::size_t);
HRESULT Meldra_Dx12_LastError();
const char *Meldra_Dx12_LastStage();
