#ifndef __EASYDIRECTX_H__
#define __EASYDIRECTX_H__
#include <tchar.h>
#include <d3d11.h>
#include <d3dcompiler.h>
#include <DirectXMath.h>


#define SAFERELEASE(x) \
	if (x) {           \
		x->Release();  \
		x = nullptr;   \
	}

class IEasyDirectX {
  protected:
	// API
	HWND hWnd;
	RECT clientRect;
	ID3D11Device* device;						// 设备
	ID3D11DeviceContext* context;				// 设备上下文
	IDXGIFactory* factory;						// 工厂(一般仅用于创建 Swap Chain)
	IDXGISwapChain* swap_chain;					// 交换链
	ID3D11Texture2D* backBuffer;				// 后缓冲区
	ID3D11RenderTargetView* render_target_view; // 渲染目标视图
	ID3D11Texture2D* depth_stencil_buffer;		// 深度缓冲区
	ID3D11DepthStencilView* depth_stencil_view; // 深度模板视图
	D3D11_VIEWPORT viewport;

	// 渲染器
	ID3DBlob* vertexShaderBlob;				// 顶点Shader字节码
	ID3D11VertexShader* vertex_shader;		// 顶点着色器
	ID3DBlob* pixelShaderBlob;				// 像素Shader字节码
	ID3D11PixelShader* pixel_shader;		// 像素着色器
	ID3D11InputLayout* input_layout;		// 输入布局
	ID3D11RasterizerState* rasterizerState; //

	// 转换矩阵
	ID3D11Buffer* transMatrices;   // 常量缓冲区(转换矩阵)
	DirectX::XMMATRIX mWorld;	   // 世界矩阵
	DirectX::XMMATRIX mView;	   // 视图矩阵
	DirectX::XMMATRIX mProjection; // 投影矩阵

	// 渲染信息
	ID3D11Buffer* vertex_buffer; // 顶点缓冲区
	ID3D11Buffer* index_buffer;	 // 索引缓冲区
	unsigned int index_count;	 // 索引数量


	// 具有可调整属性的函数均已virtual修饰
	RECT* InitClientRect();
	virtual ID3D11Device* InitDevice();
	IDXGIFactory* InitFactory();
	virtual IDXGISwapChain* InitSwapChain();
	virtual D3D11_VIEWPORT* InitViewport();
	ID3D11Texture2D* InitBackBuffer();
	ID3D11RenderTargetView* InitRenderTargetView();
	virtual ID3D11Texture2D* InitDepthStencilBuffer();
	virtual ID3D11DepthStencilView* InitDepthStencilView();
	// Shader, 建议根据实际数据结构指定或重写着色器hlsl
	virtual ID3D11VertexShader* InitVertexShader(LPCWSTR filePath, const char entryPoint[5] = "main", const char target[7] = "vs_5_0") = 0;
	virtual ID3D11PixelShader* InitPixelShader(LPCWSTR filePath, const char entryPoint[5] = "main", const char target[7] = "ps_5_0") = 0;
	// 输入布局, 建议根据实际数据结构重写
	virtual ID3D11InputLayout* InitInputLayout() = 0;
	virtual ID3D11RasterizerState* InitRasterizerState();
	virtual DirectX::XMMATRIX& InitWorldMatrix();
	virtual DirectX::XMMATRIX& InitViewMatrix();
	virtual DirectX::XMMATRIX& InitProjectionMatrix();
	virtual ID3D11Buffer* InitTransMatrices();
	virtual void INITIALIZE(HWND hWnd);
	virtual void FINALIZE();
	virtual void resize();

  public:
	IEasyDirectX();
	~IEasyDirectX();
	virtual void Render();
	void onResize();
	void onResize(WORD width, WORD height);
	void setWorldMatrix(DirectX::XMMATRIX& world);
	void setViewMatrix(DirectX::XMMATRIX& view);
	void setProjectionMatrix(DirectX::XMMATRIX& projection);
	void setVertexShader(LPCWSTR filePath, const char entryPoint[5] = "main", const char target[7] = "vs_5_0");
	void setPixelShader(LPCWSTR filePath, const char entryPoint[5] = "main", const char target[7] = "ps_5_0");

	// 旋转相关方法
	void RotateWorld(float deltaX, float deltaY, float deltaZ);
};
#endif // __EASYDIRECTX_H__