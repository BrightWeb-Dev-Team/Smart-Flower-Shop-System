import SwiftUI
import Foundation

struct ContentView: View {
    @State private var statusText = "点击测试"
    @State private var statusColor = Color.gray
    @State private var isLoading = false
    @State private var errorDetails = ""
    
    var body: some View {
        VStack(spacing: 20) {
            Circle()
                .fill(statusColor)
                .frame(width: 60, height: 60)
                .overlay(Circle().stroke(Color.white, lineWidth: 3))
            
            Text(statusText)
                .font(.title)
                .bold()
                .foregroundColor(statusColor)
            
            Button(action: fetchData) {
                Text(isLoading ? "请求中..." : "开始测试")
                    .padding()
                    .background(Color.blue)
                    .foregroundColor(.white)
                    .cornerRadius(10)
            }
            .disabled(isLoading)
            
            if !errorDetails.isEmpty {
                ScrollView {
                    Text(errorDetails)
                        .font(.system(.caption, design: .monospaced))
                        .foregroundColor(.red)
                        .frame(maxWidth: .infinity, alignment: .leading)
                        .padding()
                }
                .background(Color.red.opacity(0.1))
                .cornerRadius(8)
                .padding(.horizontal)
            }
            
            Spacer()
        }
        .padding()
    }
    
    func fetchData() {
        isLoading = true
        statusText = "连接中..."
        statusColor = .gray
        errorDetails = ""
        
        // 先测试公网接口，确认ATS配置生效
        guard let url = URL(string: "http://httpbin.org/get") else {
            updateStatus(text: "URL错误", color: .red, details: "无效的URL地址")
            return
        }
        
        URLSession.shared.dataTask(with: url) { data, response, error in
            DispatchQueue.main.async {
                self.isLoading = false
                
                if let error = error {
                    let nsError = error as NSError
                    var details = "错误码: \(nsError.code)\n描述: \(error.localizedDescription)"
                    
                    if nsError.code == -1022 {
                        details += "\n\n👉 解决方法：按下面的步骤重新配置Info.plist"
                    }
                    
                    self.updateStatus(text: "请求失败", color: .red, details: details)
                    return
                }
                
                guard let httpRes = response as? HTTPURLResponse else {
                    self.updateStatus(text: "无响应", color: .red, details: "无效的HTTP响应")
                    return
                }
                
                if httpRes.statusCode == 200 {
                    self.updateStatus(text: "✅ 网络通了！", color: .green, details: "ATS配置已生效，现在可以换回你的服务器地址了")
                } else {
                    self.updateStatus(text: "状态异常", color: .orange, details: "HTTP状态码: \(httpRes.statusCode)")
                }
            }
        }.resume()
    }
    
    func updateStatus(text: String, color: Color, details: String = "") {
        self.statusText = text
        self.statusColor = color
        self.errorDetails = details
    }
}

#Preview {
    ContentView()
}
