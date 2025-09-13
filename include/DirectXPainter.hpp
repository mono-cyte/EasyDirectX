#ifndef DIRECTXPAINTER_HPP
#define DIRECTXPAINTER_HPP
#include "EasyDirectX.h"
#include "Geo.hpp"
#include <string>

class DirectXPainter : public IEasyDirectX {
  public:
	struct Vertex {
		DirectX::XMFLOAT3 pos;
		DirectX::XMFLOAT4 rgba;
	};

	struct Geometry {
		std::vector<Vertex> vertices;
		std::vector<FACE> indices;
	};


	virtual ID3D11VertexShader* InitVertexShader(LPCWSTR filePath, const char entryPoint[5] = "main", const char target[7] = "vs_5_0") override {
		if (!device) {
			throw "Device not initialized before vertex shader";
		}

		ID3DBlob* errorBlob = nullptr;

		D3D_SHADER_MACRO macros[] = {
			{"DEBUG_MODE", "1"},
			{"MAX_BONES", "64"},
			{"USE_NORMAL_MAP", "1"},
			{NULL, NULL} // 结束标记
		};

		// 编译顶点着色器
		HRESULT hr = D3DCompileFromFile(
			filePath,						   // LPCWSTR filename
			macros,							   // Optional macros
			D3D_COMPILE_STANDARD_FILE_INCLUDE, // Optional include handler
			entryPoint,						   // Entry point
			target,							   // Target
			0,								   // Flags1
			0,								   // Flags2
			&vertexShaderBlob,				   // Compiled shader
			&errorBlob);					   // Error messages

		if (FAILED(hr)) {
			char errorMsg[128];
			if (errorBlob) {
				sprintf(errorMsg, "Failed to compile vertex shader: %s", (char*)errorBlob->GetBufferPointer());
			} else {
				sprintf(errorMsg, "Failed to compile vertex shader: %ls", filePath);
			}
			throw errorMsg;
		}

		// 创建顶点着色器
		hr = device->CreateVertexShader(
			vertexShaderBlob->GetBufferPointer(),
			vertexShaderBlob->GetBufferSize(),
			nullptr,
			&vertex_shader);
		if (FAILED(hr)) {
			throw "Failed to create vertex shader";
		}
		// 绑定顶点着色器
		context->VSSetShader(vertex_shader, nullptr, 0);

		return vertex_shader;
	}
	virtual ID3D11PixelShader* InitPixelShader(LPCWSTR filePath, const char entryPoint[5] = "main", const char target[7] = "ps_5_0") override {
		if (!device) {
			throw "Device not initialized before pixel shader";
		}

		ID3DBlob* errorBlob = nullptr;


		D3D_SHADER_MACRO macros[] = {
			{"DEBUG_MODE", "1"},
			{"MAX_BONES", "64"},
			{"USE_NORMAL_MAP", "1"},
			{NULL, NULL} // 结束标记
		};

		// 编译像素着色器
		HRESULT hr = D3DCompileFromFile(
			filePath,
			macros,
			D3D_COMPILE_STANDARD_FILE_INCLUDE,
			entryPoint,
			target,
			0,
			0,
			&pixelShaderBlob,
			&errorBlob);

		if (FAILED(hr)) {
			char errorMsg[128];
			if (errorBlob) {
				sprintf(errorMsg, "Failed to compile pixel shader: %s", (char*)errorBlob->GetBufferPointer());
			} else {
				sprintf(errorMsg, "Failed to compile pixel shader: %ls", filePath);
			}
			throw errorMsg;
		}

		// 创建像素着色器
		hr = device->CreatePixelShader(
			pixelShaderBlob->GetBufferPointer(),
			pixelShaderBlob->GetBufferSize(),
			nullptr,
			&pixel_shader);

		if (FAILED(hr)) {
			throw "Failed to create pixel shader";
		}
		// 绑定像素着色器
		context->PSSetShader(pixel_shader, nullptr, 0);
		return pixel_shader;
	}

	virtual ID3D11InputLayout* InitInputLayout() override {
		if (!device) {
			throw "Device not initialized before input layout";
		}
		if (!vertexShaderBlob) {
			throw "Vertex shader not initialized before input layout";
		}
		// 创建默认输入布局
		D3D11_INPUT_ELEMENT_DESC desc[] = {{"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
										   {"COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0}};

		HRESULT hr = device->CreateInputLayout(
			desc,
			2,
			vertexShaderBlob->GetBufferPointer(),
			vertexShaderBlob->GetBufferSize(),
			&input_layout);

		if (FAILED(hr)) {
			throw "Failed to create input layout";
		}
		context->IASetInputLayout(input_layout); // 绑定输入布局
		return input_layout;
	}


  public:
	DirectXPainter() :
		IEasyDirectX() {}
	DirectXPainter(HWND hWnd) :
		IEasyDirectX() {
		INITIALIZE(hWnd);
	}
	~DirectXPainter() {
		IEasyDirectX::~IEasyDirectX();
	}

	void CreateGeometry(Geometry geo) {
		D3D11_BUFFER_DESC vertexBufferDesc = {};
		vertexBufferDesc.Usage = D3D11_USAGE_DEFAULT;
		vertexBufferDesc.ByteWidth = sizeof(Vertex) * geo.vertices.size();
		vertexBufferDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
		vertexBufferDesc.CPUAccessFlags = 0;
		vertexBufferDesc.MiscFlags = 0;

		D3D11_SUBRESOURCE_DATA vertexData = {};
		vertexData.pSysMem = geo.vertices.data();
		vertexData.SysMemPitch = 0;
		vertexData.SysMemSlicePitch = 0;

		HRESULT hr = device->CreateBuffer(&vertexBufferDesc, &vertexData, &vertex_buffer);
		if (FAILED(hr)) {
			OutputDebugStringA("Failed to create vertex buffer\n");
			return;
		}

		// 创建索引缓冲区
		D3D11_BUFFER_DESC indexBufferDesc = {};
		indexBufferDesc.Usage = D3D11_USAGE_DEFAULT;
		indexBufferDesc.ByteWidth = sizeof(FACE) * geo.indices.size();
		indexBufferDesc.BindFlags = D3D11_BIND_INDEX_BUFFER;
		indexBufferDesc.CPUAccessFlags = 0;
		indexBufferDesc.MiscFlags = 0;

		D3D11_SUBRESOURCE_DATA indexData = {};
		indexData.pSysMem = geo.indices.data();
		indexData.SysMemPitch = 0;
		indexData.SysMemSlicePitch = 0;

		hr = device->CreateBuffer(&indexBufferDesc, &indexData, &index_buffer);
		if (FAILED(hr)) {
			OutputDebugStringA("Failed to create index buffer\n");
			return;
		}

		index_count = geo.indices.size() * 3; // 每个face有3个索引
		context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	}


	void DirectXPainter::Render() {
		// 清除渲染目标和深度模板视图
		float clearColor[] = {0.0f, 0.0f, 0.0f, 1.0f};
		context->ClearRenderTargetView(render_target_view, clearColor);
		context->ClearDepthStencilView(depth_stencil_view, D3D11_CLEAR_DEPTH, 1.0f, 0);

		// 检查是否有有效的缓冲区
		if (!vertex_buffer) {
			OutputDebugStringA("Vertex buffer is null\n");
			return;
		}

		if (!index_buffer) {
			OutputDebugStringA("Index buffer is null\n");
			return;
		}

		// 设置顶点缓冲区
		UINT stride = sizeof(Vertex);
		UINT offset = 0;
		context->IASetVertexBuffers(0, 1, &vertex_buffer, &stride, &offset);

		// 设置索引缓冲区
		context->IASetIndexBuffer(index_buffer, DXGI_FORMAT_R32_UINT, 0);

		// 设置输入布局
		if (input_layout) {
			context->IASetInputLayout(input_layout);
		} else {
			OutputDebugStringA("Input layout is null\n");
		}

		// 设置图元拓扑
		context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

		// 设置着色器
		if (vertex_shader) {
			context->VSSetShader(vertex_shader, nullptr, 0);
		} else {
			OutputDebugStringA("Vertex shader is null\n");
		}

		if (pixel_shader) {
			context->PSSetShader(pixel_shader, nullptr, 0);
		} else {
			OutputDebugStringA("Pixel shader is null\n");
		}

		// 设置常量缓冲区（如果有的话）
		if (transMatrices) {
			context->VSSetConstantBuffers(0, 1, &transMatrices);
		}

		// 绘制几何体
		if (index_count > 0) {
			OutputDebugStringA(("Drawing " + std::to_string(index_count) + " indices\n").c_str());
			context->DrawIndexed(index_count, 0, 0);
		} else {
			OutputDebugStringA("Index count is zero\n");
		}

		// 呈现
		if (swap_chain) {
			swap_chain->Present(0, 0);
		} else {
			OutputDebugStringA("Swap chain is null\n");
		}
	}
};
#endif