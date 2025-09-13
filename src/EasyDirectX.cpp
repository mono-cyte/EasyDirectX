#include "EasyDirectX.h"
#include "stdio.h"


RECT* IEasyDirectX::InitClientRect() {
	if (!hWnd) {
		throw "Window not initialized before client rect";
	}
	GetClientRect(hWnd, &clientRect);
	return &clientRect;
}


ID3D11Device* IEasyDirectX::InitDevice() {
	// 创建 Device

	// 特性等价数组
	D3D_FEATURE_LEVEL pFeatureLevels[] = {
		D3D_FEATURE_LEVEL_11_0,
		D3D_FEATURE_LEVEL_10_1,
		D3D_FEATURE_LEVEL_10_0,
		D3D_FEATURE_LEVEL_9_3,
		D3D_FEATURE_LEVEL_9_2,
		D3D_FEATURE_LEVEL_9_1,
	}; // 定义不同的 DirectX 功能级别

	// 正式创建 Device
	HRESULT hr = D3D11CreateDevice(
		nullptr,				   // 使用默认的显示适配器
		D3D_DRIVER_TYPE_HARDWARE,  // 使用硬件加速
		nullptr,				   // 使用默认的软件驱动
		0,						   // 默认多线程模式, DirectX 会自动处理必要的同步
		pFeatureLevels,			   // 设备功能级别, 用于兼容性检查
		ARRAYSIZE(pFeatureLevels), // 数组元素数量
		D3D11_SDK_VERSION,		   // Direct3D 当前版本, 用于兼容性检查
		&device,				   // [OUT] 设备
		nullptr,				   // [OUT] 设备功能级别
		&context				   // [OUT] 当前设备上下文, 需要手动释放
	);

	if (FAILED(hr)) {
		throw "Failed to create device";
	}

	return device;
}


IDXGIFactory* IEasyDirectX::InitFactory() {
	HRESULT hr = CreateDXGIFactory(__uuidof(IDXGIFactory), (void**)&factory);
	if (FAILED(hr)) {
		throw "Failed to create factory";
	}
	return factory;
}


IDXGISwapChain* IEasyDirectX::InitSwapChain() {
	if (!factory) {
		throw "Factory not initialized before swap chain";
	}

	// 创建 Swap Chain

	// 准备参数
	DXGI_RATIONAL refresh_rate = {0}; // 赋值于DXGI_MODE_DESC的RefreshRate
	refresh_rate.Numerator = 60;	  // 分子 = 60
	refresh_rate.Denominator = 1;	  // 分母 = 1
									  // 表示刷新频率为60Hz


	DXGI_MODE_DESC buffer_desc = {0};									 // 赋值于DXGI_SWAP_CHAIN_DESC的BufferDesc
	buffer_desc.Width = clientRect.right - clientRect.left;				 // 使用窗口大小
	buffer_desc.Height = clientRect.bottom - clientRect.top;			 // 使用窗口大小
	buffer_desc.RefreshRate = refresh_rate;								 // 刷新频率
	buffer_desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;					 // 交换链中像素存储格式
	buffer_desc.ScanlineOrdering = DXGI_MODE_SCANLINE_ORDER_UNSPECIFIED; // 扫描线顺序: 未指定
	buffer_desc.Scaling = DXGI_MODE_SCALING_UNSPECIFIED;				 // 缩放模式: 未指定


	DXGI_SWAP_CHAIN_DESC swap_chain_desc = {0};
	swap_chain_desc.BufferDesc = buffer_desc;					   // 缓冲区属性
	swap_chain_desc.BufferCount = 1;							   // 缓冲区数量
	swap_chain_desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT; // 缓冲区使用方式: 缓冲区将用作渲染目标
	swap_chain_desc.Flags = 0;									   // 交换链标志(特殊行为控制)
	swap_chain_desc.OutputWindow = hWnd;						   // 输出窗口绑定 *关键*
	swap_chain_desc.SampleDesc = {1, 0};						   // 采样属性: 1个采样, 无质量
	swap_chain_desc.Windowed = TRUE;							   // 交换链是否全屏: true: 窗口; false: 全屏
	swap_chain_desc.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;		   // 交换链Present方式: 丢弃缓冲区内容(提高性能)

	// 正式创建 Swap Chain

	HRESULT hr = factory->CreateSwapChain(device, &swap_chain_desc, &swap_chain);
	if (FAILED(hr)) {
		throw "Failed to create swap chain";
	}

	return swap_chain;
}


D3D11_VIEWPORT* IEasyDirectX::InitViewport() {

	// 创建视口
	viewport.TopLeftX = clientRect.left;
	viewport.TopLeftY = clientRect.top;
	viewport.Width = clientRect.right - clientRect.left;  // 窗口宽度
	viewport.Height = clientRect.bottom - clientRect.top; // 窗口高度
	viewport.MinDepth = 0.0f;							  // 最小深度
	viewport.MaxDepth = 1.0f;							  // 最大深度
	context->RSSetViewports(1, &viewport);				  // 绑定到管线

	return &viewport;
}


ID3D11Texture2D* IEasyDirectX::InitBackBuffer() {
	if (!swap_chain) {
		throw "Swap chain not initialized before render target view";
	}

	HRESULT hr = swap_chain->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&backBuffer);
	if (FAILED(hr)) {
		throw "Failed to get back buffer";
	}
	return backBuffer;
}


ID3D11RenderTargetView* IEasyDirectX::InitRenderTargetView() {
	if (!device) {
		throw "Device not initialized before render target view";
	}
	if (!swap_chain) {
		throw "Swap chain not initialized before render target view";
	}
	if (!backBuffer) {
		throw "Back buffer not initialized before render target view";
	}

	HRESULT hr = device->CreateRenderTargetView(backBuffer, nullptr, &render_target_view);
	if (FAILED(hr)) {
		throw "Failed to create render target view";
	}
	return render_target_view;
}


ID3D11Texture2D* IEasyDirectX::InitDepthStencilBuffer() {
	if (!device) {
		throw "Device not initialized before depth stencil buffer";
	}

	// 创建深度/模板缓冲区
	// 准备参数
	D3D11_TEXTURE2D_DESC depthStencilDesc = {0};
	depthStencilDesc.Width = clientRect.right - clientRect.left;  // 缓冲区宽度
	depthStencilDesc.Height = clientRect.bottom - clientRect.top; // 缓冲区高度
	depthStencilDesc.MipLevels = 1;
	depthStencilDesc.ArraySize = 1;
	depthStencilDesc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT; // 24位深度 + 8位模板
	depthStencilDesc.SampleDesc.Count = 1;
	depthStencilDesc.SampleDesc.Quality = 0;
	depthStencilDesc.Usage = D3D11_USAGE_DEFAULT;
	depthStencilDesc.BindFlags = D3D11_BIND_DEPTH_STENCIL;

	// 创建深度缓冲区 Texture
	device->CreateTexture2D(&depthStencilDesc, nullptr, &depth_stencil_buffer);

	return depth_stencil_buffer;
}


ID3D11DepthStencilView* IEasyDirectX::InitDepthStencilView() {
	if (!device) {
		throw "Device not initialized before depth stencil view";
	}
	if (!depth_stencil_buffer) {
		throw "Depth stencil buffer not initialized before depth stencil view";
	}
	// 创建深度/模板视图
	// 准备参数
	D3D11_DEPTH_STENCIL_VIEW_DESC depthStencilViewDesc = {};
	depthStencilViewDesc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT; // 24位深度 + 8位模板
	depthStencilViewDesc.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;
	depthStencilViewDesc.Texture2D.MipSlice = 0;

	// 正式创建深度/模板视图
	HRESULT hr = device->CreateDepthStencilView(depth_stencil_buffer, &depthStencilViewDesc, &depth_stencil_view);
	if (FAILED(hr)) {
		throw "Failed to create depth stencil view";
	}

	// 绑定到管线
	context->OMSetRenderTargets(1, &render_target_view, depth_stencil_view);
	return depth_stencil_view;
}


// ID3D11VertexShader* IEasyDirectX::InitVertexShader(LPCWSTR filePath, const char entryPoint[5], const char target[7]) {
// 	if (!device) {
// 		throw "Device not initialized before vertex shader";
// 	}

// 	ID3DBlob* errorBlob = nullptr;

// 	D3D_SHADER_MACRO macros[] = {
// 		{"DEBUG_MODE", "1"},
// 		{"MAX_BONES", "64"},
// 		{"USE_NORMAL_MAP", "1"},
// 		{NULL, NULL} // 结束标记
// 	};

// 	// 编译顶点着色器
// 	HRESULT hr = D3DCompileFromFile(
// 		filePath,						   // LPCWSTR filename
// 		macros,							   // Optional macros
// 		D3D_COMPILE_STANDARD_FILE_INCLUDE, // Optional include handler
// 		entryPoint,						   // Entry point
// 		target,							   // Target
// 		0,								   // Flags1
// 		0,								   // Flags2
// 		&vertexShaderBlob,				   // Compiled shader
// 		&errorBlob);					   // Error messages

// 	if (FAILED(hr)) {
// 		char errorMsg[128];
// 		if (errorBlob) {
// 			sprintf(errorMsg, "Failed to compile vertex shader: %s", (char*)errorBlob->GetBufferPointer());
// 		} else {
// 			sprintf(errorMsg, "Failed to compile vertex shader: %ls", filePath);
// 		}
// 		throw errorMsg;
// 	}

// 	// 创建顶点着色器
// 	hr = device->CreateVertexShader(
// 		vertexShaderBlob->GetBufferPointer(),
// 		vertexShaderBlob->GetBufferSize(),
// 		nullptr,
// 		&vertex_shader);
// 	if (FAILED(hr)) {
// 		throw "Failed to create vertex shader";
// 	}
// 	// 绑定顶点着色器
// 	context->VSSetShader(vertex_shader, nullptr, 0);

// 	return vertex_shader;
// }


// ID3D11PixelShader* IEasyDirectX::InitPixelShader(LPCWSTR filePath, const char entryPoint[5], const char target[7]) {
// 	if (!device) {
// 		throw "Device not initialized before pixel shader";
// 	}

// 	ID3DBlob* errorBlob = nullptr;


// 	D3D_SHADER_MACRO macros[] = {
// 		{"DEBUG_MODE", "1"},
// 		{"MAX_BONES", "64"},
// 		{"USE_NORMAL_MAP", "1"},
// 		{NULL, NULL} // 结束标记
// 	};

// 	// 编译像素着色器
// 	HRESULT hr = D3DCompileFromFile(
// 		filePath,
// 		macros,
// 		D3D_COMPILE_STANDARD_FILE_INCLUDE,
// 		entryPoint,
// 		target,
// 		0,
// 		0,
// 		&pixelShaderBlob,
// 		&errorBlob);

// 	if (FAILED(hr)) {
// 		char errorMsg[128];
// 		if (errorBlob) {
// 			sprintf(errorMsg, "Failed to compile pixel shader: %s", (char*)errorBlob->GetBufferPointer());
// 		} else {
// 			sprintf(errorMsg, "Failed to compile pixel shader: %ls", filePath);
// 		}
// 		throw errorMsg;
// 	}

// 	// 创建像素着色器
// 	hr = device->CreatePixelShader(
// 		pixelShaderBlob->GetBufferPointer(),
// 		pixelShaderBlob->GetBufferSize(),
// 		nullptr,
// 		&pixel_shader);

// 	if (FAILED(hr)) {
// 		throw "Failed to create pixel shader";
// 	}
// 	// 绑定像素着色器
// 	context->PSSetShader(pixel_shader, nullptr, 0);
// 	return pixel_shader;
// }


// ID3D11InputLayout* IEasyDirectX::InitInputLayout() {
// 	if (!device) {
// 		throw "Device not initialized before input layout";
// 	}
// 	if (!vertexShaderBlob) {
// 		throw "Vertex shader not initialized before input layout";
// 	}
// 	// 创建默认输入布局
// 	D3D11_INPUT_ELEMENT_DESC desc[] = {{"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
// 									   {"COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0}};

// 	HRESULT hr = device->CreateInputLayout(
// 		desc,
// 		2,
// 		vertexShaderBlob->GetBufferPointer(),
// 		vertexShaderBlob->GetBufferSize(),
// 		&input_layout);

// 	if (FAILED(hr)) {
// 		throw "Failed to create input layout";
// 	}
// 	context->IASetInputLayout(input_layout); // 绑定输入布局
// 	return input_layout;
// }


ID3D11RasterizerState* IEasyDirectX::InitRasterizerState() {
	if (!device) {
		throw "Device not initialized before rasterizer state";
	}

	D3D11_RASTERIZER_DESC rasterizerDesc = {};
	rasterizerDesc.FillMode = D3D11_FILL_SOLID;
	rasterizerDesc.CullMode = D3D11_CULL_NONE;
	rasterizerDesc.FrontCounterClockwise = FALSE;
	rasterizerDesc.DepthBias = 0;
	rasterizerDesc.DepthBiasClamp = 0.0f;
	rasterizerDesc.SlopeScaledDepthBias = 0.0f;
	rasterizerDesc.DepthClipEnable = TRUE;
	rasterizerDesc.ScissorEnable = FALSE;
	rasterizerDesc.MultisampleEnable = FALSE;
	rasterizerDesc.AntialiasedLineEnable = TRUE; // 启用抗锯齿线条

	HRESULT hr = device->CreateRasterizerState(&rasterizerDesc, &rasterizerState);
	if (FAILED(hr)) {
		throw "Failed to create rasterizer state";
	}

	context->RSSetState(rasterizerState);
	return rasterizerState;
}


DirectX::XMMATRIX& IEasyDirectX::InitWorldMatrix() {
	mWorld = DirectX::XMMatrixIdentity(); // 单位矩阵
	return mWorld;
}


DirectX::XMMATRIX& IEasyDirectX::InitViewMatrix() {
	mView = DirectX::XMMatrixLookAtRH(				   // 右手系
		DirectX::XMVectorSet(0.0f, 0.0f, 5.0f, 0.0f),  // 相机位置
		DirectX::XMVectorSet(0.0f, 0.0f, 0.0f, 0.0f),  // 观察目标(此处为向-Z轴看)
		DirectX::XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f)); // 上向量, 与观察向量叉积->相机坐标系下的x轴向量
	return mView;
}


DirectX::XMMATRIX& IEasyDirectX::InitProjectionMatrix() {
	if (!viewport.Width || !viewport.Height) {
		throw "Viewport not initialized before projection matrix";
	}
	float fov = DirectX::XM_PI / 4.0f;							   // 视野角
	float aspect = (float)viewport.Width / (float)viewport.Height; // 宽高比
	float nearZ = 0.01f;										   // 近裁剪平面
	float farZ = 100.0f;										   // 远裁剪平面
	mProjection = DirectX::XMMatrixPerspectiveFovRH(fov, aspect, nearZ, farZ);
	return mProjection;
}


ID3D11Buffer* IEasyDirectX::InitTransMatrices() {
	if (!device) {
		throw "Device not initialized before trans matrices";
	}

	// 常量缓冲区: 用于存储转换矩阵
	D3D11_BUFFER_DESC constantBufferDesc = {0};
	constantBufferDesc.ByteWidth = sizeof(DirectX::XMMATRIX) * 3; // 3个矩阵
	constantBufferDesc.Usage = D3D11_USAGE_DEFAULT;				  // GPU可读写,CPU不可读写
	constantBufferDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;	  // 绑定到着色器
	constantBufferDesc.CPUAccessFlags = 0;						  // CPU不可访问
	constantBufferDesc.MiscFlags = 0;							  // 特殊功能
	constantBufferDesc.StructureByteStride = 0;					  // 不使用结构化缓冲区,创建普通的常量缓冲区

	HRESULT hr = device->CreateBuffer(&constantBufferDesc, nullptr, &transMatrices);
	if (FAILED(hr)) {
		throw "Failed to create Transformation Matrix constant buffer";
	}

	// 绑定到顶点着色器槽位0
	context->VSSetConstantBuffers(0, 1, &transMatrices);
	// 绑定到像素着色器槽位0(暂时不使用)
	// context->PSSetConstantBuffers(0, 1, &transMatrices);

	// 1. 世界矩阵: 控制物体在3D空间中的位置
	InitWorldMatrix();
	// 2. 视图矩阵: 控制摄像机位置方向
	InitViewMatrix();
	// 3. 投影矩阵: 控制摄像机视野范围
	InitProjectionMatrix();

	// 矩阵传递给GPU作为常量缓冲区
	context->UpdateSubresource(transMatrices, 0, nullptr, &mWorld, 0, 0);
	context->UpdateSubresource(transMatrices, 1, nullptr, &mView, 0, 0);
	context->UpdateSubresource(transMatrices, 2, nullptr, &mProjection, 0, 0);
	return transMatrices;
}


void IEasyDirectX::INITIALIZE(HWND hWnd) {
	if (!hWnd) {
		throw "Invalid window handle";
	}
	this->hWnd = hWnd;
	try {
		InitClientRect();
		InitDevice();
		InitFactory();
		InitSwapChain();
		InitViewport();
		InitBackBuffer();
		InitRenderTargetView();
		InitDepthStencilBuffer();
		InitDepthStencilView();
		InitVertexShader(L"VS.hlsl");
		InitPixelShader(L"PS.hlsl");
		InitRasterizerState();
		InitInputLayout();
		InitTransMatrices();

		// 初始化旋转角度
	} catch (const char* error) {
		MessageBoxA(nullptr, error, "Initialization Error", MB_OK | MB_ICONERROR);
		throw;
	}
}


void IEasyDirectX::FINALIZE() {
	// 首先释放依赖项
	SAFERELEASE(index_buffer);
	SAFERELEASE(vertex_buffer);
	SAFERELEASE(transMatrices);

	// 释放渲染状态对象
	SAFERELEASE(rasterizerState);
	SAFERELEASE(input_layout);

	// 释放着色器和相关资源
	SAFERELEASE(vertex_shader);
	SAFERELEASE(pixel_shader);
	SAFERELEASE(vertexShaderBlob);
	SAFERELEASE(pixelShaderBlob);

	// 释放渲染目标和深度模板视图
	SAFERELEASE(render_target_view);
	SAFERELEASE(depth_stencil_view);
	SAFERELEASE(depth_stencil_buffer);

	// 释放核心对象
	SAFERELEASE(swap_chain); // 交换链应在device之前释放
	SAFERELEASE(context);
	SAFERELEASE(device);
	SAFERELEASE(factory);
}


IEasyDirectX::IEasyDirectX() :
	hWnd(nullptr),
	device(nullptr),
	context(nullptr),
	swap_chain(nullptr),
	backBuffer(nullptr),
	render_target_view(nullptr),
	depth_stencil_buffer(nullptr),
	depth_stencil_view(nullptr),
	viewport({0}),
	vertexShaderBlob(nullptr),
	pixelShaderBlob(nullptr),
	vertex_shader(nullptr),
	pixel_shader(nullptr),
	input_layout(nullptr),
	transMatrices(nullptr),
	mWorld(),
	mView(),
	mProjection(),
	vertex_buffer(nullptr),
	index_buffer(nullptr),
	index_count(0) {}


IEasyDirectX::~IEasyDirectX() {
	FINALIZE();
}



void IEasyDirectX::Render() {
	float clearColor[4] = {0.0f, 0.0f, 0.0f, 0.0f};
	context->ClearRenderTargetView(render_target_view, clearColor);
	context->ClearDepthStencilView(depth_stencil_view, D3D11_CLEAR_DEPTH, 1.0f, 0);

	if (!vertex_buffer) {
		throw "Vertex buffer not initialized before render";
	}

	// 绘制片元
	context->DrawIndexed(index_count, 0, 0);

	// 提交帧
	swap_chain->Present(1, 0);
}


void IEasyDirectX::resize() {
	// Resize前释放资源
	SAFERELEASE(render_target_view);
	SAFERELEASE(depth_stencil_view);
	SAFERELEASE(depth_stencil_buffer);
	SAFERELEASE(backBuffer);

	WORD width = clientRect.right - clientRect.left;
	WORD height = clientRect.bottom - clientRect.top;

	// 调整交换链缓冲区大小
	HRESULT hr = swap_chain->ResizeBuffers(
		1,							// 缓冲区数量
		width,						// 宽度 (窗口宽度)
		height,						// 高度 (窗口高度)
		DXGI_FORMAT_R8G8B8A8_UNORM, // 格式
		0							// 标志
	);
	if (FAILED(hr)) {
		throw "Failed to resize swap chain buffers";
	}

	// 重新创建渲染目标
	InitBackBuffer();
	InitRenderTargetView();
	InitDepthStencilBuffer();
	InitDepthStencilView();
	InitViewport();
	// 重新计算投影矩阵(宽高比已改变)
	if (viewport.Width > 0 && viewport.Height > 0) {
		InitProjectionMatrix();
		// 更新GPU中的投影矩阵
		context->UpdateSubresource(transMatrices, 2, nullptr, &mProjection, 0, 0);
	}

	return;
}


void IEasyDirectX::onResize() {
	InitClientRect();
	resize();
}


void IEasyDirectX::onResize(WORD width, WORD height) {
	clientRect.right = clientRect.left + width;
	clientRect.bottom = clientRect.top + height;
	resize();
}


void IEasyDirectX::setWorldMatrix(DirectX::XMMATRIX& world) {
	mWorld = world;
	context->UpdateSubresource(transMatrices, 0, nullptr, &mWorld, 0, 0);
}


void IEasyDirectX::setViewMatrix(DirectX::XMMATRIX& view) {
	mView = view;
	context->UpdateSubresource(transMatrices, 1, nullptr, &mView, 0, 0);
}


void IEasyDirectX::setProjectionMatrix(DirectX::XMMATRIX& projection) {
	mProjection = projection;
	context->UpdateSubresource(transMatrices, 2, nullptr, &mProjection, 0, 0);
}

// 更新旋转角度

void IEasyDirectX::RotateWorld(float deltaX, float deltaY, float deltaZ) {
	DirectX::XMMATRIX rotationXMatrix = DirectX::XMMatrixRotationX(deltaX);
	DirectX::XMMATRIX rotationYMatrix = DirectX::XMMatrixRotationY(deltaY);
	DirectX::XMMATRIX rotationZMatrix = DirectX::XMMatrixRotationZ(deltaZ);
	mWorld = rotationXMatrix * rotationYMatrix * rotationZMatrix * mWorld;
	setWorldMatrix(mWorld);
}


void IEasyDirectX::setVertexShader(LPCWSTR filePath, const char entryPoint[5], const char target[7]) {
	InitVertexShader(filePath, entryPoint, target);
}
void IEasyDirectX::setPixelShader(LPCWSTR filePath, const char entryPoint[5], const char target[7]) {
	InitPixelShader(filePath, entryPoint, target);
}