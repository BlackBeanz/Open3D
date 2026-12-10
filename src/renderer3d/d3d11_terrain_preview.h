/* Open3D Direct3D terrain preview; GNU GPL-2.0-only. */
#pragma once
#include "terrain_region.h"
#include <d3d11.h>
#include <d3dcompiler.h>
#include <wrl/client.h>
#include <string_view>
#include <utility>

namespace open3d {
// Draw a non-interactive inset after the existing sprite framebuffer.
class D3D11TerrainPreview {
    using Compile = std::string_view (*)(std::string_view, std::string_view, std::string_view,
        Microsoft::WRL::ComPtr<ID3DBlob> &);
    Microsoft::WRL::ComPtr<ID3D11VertexShader> vs, background_vs;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> ps, background_ps;
    Microsoft::WRL::ComPtr<ID3D11InputLayout> layout;
    Microsoft::WRL::ComPtr<ID3D11Buffer> vertex_buffer, index_buffer, constants;
    Microsoft::WRL::ComPtr<ID3D11RasterizerState> rasterizer;
    Microsoft::WRL::ComPtr<ID3D11DepthStencilState> depth_state, no_depth;
    Microsoft::WRL::ComPtr<ID3D11DepthStencilView> depth_view;
    TerrainRegion uploaded;
    TerrainGeometry geometry;
    UINT depth_width = 0, depth_height = 0;
    static constexpr char shader[] = R"HLSL(
cbuffer Camera : register(b0) { float4 row_x; float4 row_y; float4 row_z; };
struct VOut { float4 pos : SV_POSITION; float3 world : TEXCOORD0; };
VOut vs_main(float3 p : POSITION) {
    VOut o; float4 v = float4(p,1);
    o.pos = float4(dot(row_x,v),dot(row_y,v),dot(row_z,v),1); o.world = p; return o;
}
float4 ps_main(VOut i) : SV_TARGET {
    float3 n = normalize(cross(ddx(i.world),ddy(i.world)));
    if (n.z < 0) n = -n;
    float light = 0.45 + 0.55*saturate(dot(n,normalize(float3(-0.4,-0.6,1))));
    float3 base = lerp(float3(0.19,0.43,0.22),float3(0.55,0.60,0.32),saturate(i.world.z/256));
    return float4(base*light,1);
}
float4 vs_bg(uint id : SV_VertexID) : SV_POSITION {
    return float4(id == 2 ? 3 : -1, id == 1 ? -3 : 1,0,1);
}
float4 ps_bg() : SV_TARGET { return float4(0.09,0.13,0.18,1); }
)HLSL";
public:
    bool Init(ID3D11Device *device, Compile compile)
    {
        Microsoft::WRL::ComPtr<ID3DBlob> code;
        if (!compile(shader,"vs_main","vs_4_0",code).empty() ||
            FAILED(device->CreateVertexShader(code->GetBufferPointer(),code->GetBufferSize(),nullptr,&vs))) return false;
        const D3D11_INPUT_ELEMENT_DESC element{"POSITION",0,DXGI_FORMAT_R32G32B32_FLOAT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0};
        if (FAILED(device->CreateInputLayout(&element,1,code->GetBufferPointer(),code->GetBufferSize(),&layout))) return false;
        code.Reset();
        if (!compile(shader,"ps_main","ps_4_0",code).empty() ||
            FAILED(device->CreatePixelShader(code->GetBufferPointer(),code->GetBufferSize(),nullptr,&ps))) return false;
        code.Reset();
        if (!compile(shader,"vs_bg","vs_4_0",code).empty() ||
            FAILED(device->CreateVertexShader(code->GetBufferPointer(),code->GetBufferSize(),nullptr,&background_vs))) return false;
        code.Reset();
        if (!compile(shader,"ps_bg","ps_4_0",code).empty() ||
            FAILED(device->CreatePixelShader(code->GetBufferPointer(),code->GetBufferSize(),nullptr,&background_ps))) return false;
        D3D11_BUFFER_DESC cb{}; cb.ByteWidth=sizeof(CameraRows); cb.Usage=D3D11_USAGE_DEFAULT; cb.BindFlags=D3D11_BIND_CONSTANT_BUFFER;
        if (FAILED(device->CreateBuffer(&cb,nullptr,&constants))) return false;
        D3D11_RASTERIZER_DESC rs{}; rs.FillMode=D3D11_FILL_SOLID; rs.CullMode=D3D11_CULL_NONE; rs.DepthClipEnable=TRUE;
        if (FAILED(device->CreateRasterizerState(&rs,&rasterizer))) return false;
        D3D11_DEPTH_STENCIL_DESC ds{}; ds.DepthEnable=TRUE; ds.DepthWriteMask=D3D11_DEPTH_WRITE_MASK_ALL; ds.DepthFunc=D3D11_COMPARISON_LESS_EQUAL;
        ds.StencilReadMask=D3D11_DEFAULT_STENCIL_READ_MASK; ds.StencilWriteMask=D3D11_DEFAULT_STENCIL_WRITE_MASK;
        ds.FrontFace={D3D11_STENCIL_OP_KEEP,D3D11_STENCIL_OP_KEEP,D3D11_STENCIL_OP_KEEP,D3D11_COMPARISON_ALWAYS};
        ds.BackFace=ds.FrontFace;
        if (FAILED(device->CreateDepthStencilState(&ds,&depth_state))) return false;
        ds.DepthEnable=FALSE; ds.DepthWriteMask=D3D11_DEPTH_WRITE_MASK_ZERO;
        return SUCCEEDED(device->CreateDepthStencilState(&ds,&no_depth));
    }
    bool Draw(ID3D11Device *device, ID3D11DeviceContext *ctx, ID3D11RenderTargetView *target,
        const TerrainRegion &snapshot, UINT width, UINT height, float yaw)
    {
        if (snapshot.heights.empty() || width < 400 || height < 300) return true;
        if (!(snapshot == uploaded)) {
            auto next=BuildRegion(snapshot);
            if (next.indices.empty()) return true;
            D3D11_BUFFER_DESC b{}; b.Usage=D3D11_USAGE_IMMUTABLE;
            D3D11_SUBRESOURCE_DATA data{};
            Microsoft::WRL::ComPtr<ID3D11Buffer> vb, ib;
            b.ByteWidth=static_cast<UINT>(next.vertices.size()*sizeof(TerrainVertex)); b.BindFlags=D3D11_BIND_VERTEX_BUFFER;
            data.pSysMem=next.vertices.data();
            if (FAILED(device->CreateBuffer(&b,&data,&vb))) return false;
            b.ByteWidth=static_cast<UINT>(next.indices.size()*sizeof(std::uint32_t)); b.BindFlags=D3D11_BIND_INDEX_BUFFER;
            data.pSysMem=next.indices.data();
            if (FAILED(device->CreateBuffer(&b,&data,&ib))) return false;
            vertex_buffer=std::move(vb); index_buffer=std::move(ib); geometry=std::move(next); uploaded=snapshot;
        }
        if (!depth_view || depth_width != width || depth_height != height) {
            D3D11_TEXTURE2D_DESC d{}; d.Width=width; d.Height=height; d.MipLevels=1; d.ArraySize=1;
            d.Format=DXGI_FORMAT_D24_UNORM_S8_UINT; d.SampleDesc.Count=1; d.Usage=D3D11_USAGE_DEFAULT; d.BindFlags=D3D11_BIND_DEPTH_STENCIL;
            Microsoft::WRL::ComPtr<ID3D11Texture2D> texture;
            Microsoft::WRL::ComPtr<ID3D11DepthStencilView> view;
            if (FAILED(device->CreateTexture2D(&d,nullptr,&texture)) || FAILED(device->CreateDepthStencilView(texture.Get(),nullptr,&view))) return false;
            depth_view=std::move(view); depth_width=width; depth_height=height;
        }
        const float w=static_cast<float>(width)*0.42f, h=static_cast<float>(height)*0.42f;
        const D3D11_VIEWPORT viewport{static_cast<float>(width)-w-8,static_cast<float>(height)-h-32,w,h,0,1};
        const CameraRows camera=FitCamera(geometry,w/h,yaw);
        ctx->UpdateSubresource(constants.Get(),0,nullptr,&camera,0,0);
        ctx->RSSetViewports(1,&viewport); ctx->RSSetState(rasterizer.Get());
        ctx->OMSetBlendState(nullptr,nullptr,0xffffffffu);
        ctx->OMSetRenderTargets(1,&target,depth_view.Get());
        ctx->ClearDepthStencilView(depth_view.Get(),D3D11_CLEAR_DEPTH,1,0);
        ctx->OMSetDepthStencilState(no_depth.Get(),0);
        ctx->IASetInputLayout(nullptr); ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        ctx->VSSetShader(background_vs.Get(),nullptr,0); ctx->PSSetShader(background_ps.Get(),nullptr,0); ctx->Draw(3,0);
        ctx->OMSetDepthStencilState(depth_state.Get(),0);
        ctx->IASetInputLayout(layout.Get());
        const UINT stride=sizeof(TerrainVertex), offset=0;
        ctx->IASetVertexBuffers(0,1,vertex_buffer.GetAddressOf(),&stride,&offset);
        ctx->IASetIndexBuffer(index_buffer.Get(),DXGI_FORMAT_R32_UINT,0);
        ctx->VSSetShader(vs.Get(),nullptr,0); ctx->PSSetShader(ps.Get(),nullptr,0);
        ctx->VSSetConstantBuffers(0,1,constants.GetAddressOf());
        ctx->DrawIndexed(static_cast<UINT>(geometry.indices.size()),0,0);
        return true;
    }
};
} // namespace open3d
