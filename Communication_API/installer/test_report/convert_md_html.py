import markdown
import os
import sys
from pathlib import Path

def convert_md_to_html(md_file_path, output_file_path=None, css_style=None):
    """
    將Markdown檔案轉換為HTML檔案
    
    參數:
        md_file_path (str): Markdown檔案路徑
        output_file_path (str): 輸出HTML檔案路徑 (可選)
        css_style (str): 自訂CSS樣式 (可選)
    
    返回:
        str: 生成的HTML內容
    """
    # 檢查輸入檔案是否存在
    if not os.path.exists(md_file_path):
        raise FileNotFoundError(f"找不到檔案: {md_file_path}")
    
    # 讀取Markdown內容
    with open(md_file_path, 'r', encoding='utf-8') as f:
        md_content = f.read()
    
    # 轉換Markdown為HTML
    html_content = markdown.markdown(
        md_content,
        extensions=[
            'extra',           # 表格、註腳等
            'codehilite',      # 程式碼高亮
            'toc',             # 目錄
            'nl2br',           # 換行轉換
            'sane_lists',      # 更智慧的清單
        ]
    )
    
    # 預設CSS樣式
    default_css = """
    <style>
        body {
            font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, 'Helvetica Neue', Arial, sans-serif;
            max-width: 800px;
            margin: 40px auto;
            padding: 20px;
            line-height: 1.6;
            color: #333;
            background-color: #fafafa;
        }
        h1, h2, h3, h4, h5, h6 {
            color: #2c3e50;
            margin-top: 24px;
            margin-bottom: 16px;
        }
        h1 { border-bottom: 2px solid #3498db; padding-bottom: 8px; }
        h2 { border-bottom: 1px solid #eaecef; padding-bottom: 6px; }
        a { color: #3498db; text-decoration: none; }
        a:hover { text-decoration: underline; }
        code {
            background-color: #f0f0f0;
            padding: 2px 6px;
            border-radius: 3px;
            font-family: 'SF Mono', Monaco, Consolas, monospace;
            font-size: 0.9em;
        }
        pre {
            background-color: #f6f8fa;
            padding: 16px;
            border-radius: 6px;
            overflow-x: auto;
            border: 1px solid #e1e4e8;
        }
        pre code {
            background-color: transparent;
            padding: 0;
        }
        blockquote {
            border-left: 4px solid #3498db;
            padding: 0 16px;
            color: #555;
            background-color: #f8f9fa;
            margin: 16px 0;
        }
        table {
            border-collapse: collapse;
            width: 100%;
            margin: 16px 0;
        }
        th, td {
            border: 1px solid #ddd;
            padding: 8px 12px;
            text-align: left;
        }
        th {
            background-color: #f2f2f2;
        }
        img { max-width: 100%; height: auto; }
        ul, ol { padding-left: 24px; }
        hr { border: none; border-top: 2px solid #eaecef; margin: 24px 0; }
    </style>
    """
    
    # 構建完整的HTML文檔
    full_html = f"""<!DOCTYPE html>
<html lang="zh-TW">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>{Path(md_file_path).stem}</title>
    {css_style if css_style else default_css}
</head>
<body>
    {html_content}
</body>
</html>
"""
    
    # 如果指定了輸出檔案路徑，則寫入檔案
    if output_file_path:
        with open(output_file_path, 'w', encoding='utf-8') as f:
            f.write(full_html)
        print(f"✅ HTML 已成功生成: {output_file_path}")
    
    return full_html

def batch_convert(directory_path, output_dir=None):
    """
    批次轉換目錄中的所有Markdown檔案
    
    參數:
        directory_path (str): 包含Markdown檔案的目錄
        output_dir (str): 輸出目錄 (可選)
    """
    if output_dir is None:
        output_dir = directory_path
    
    # 確保輸出目錄存在
    Path(output_dir).mkdir(parents=True, exist_ok=True)
    
    md_files = list(Path(directory_path).glob('*.md'))
    
    if not md_files:
        print(f"在 {directory_path} 中找不到任何 .md 檔案")
        return
    
    print(f"找到 {len(md_files)} 個Markdown檔案，開始轉換...")
    
    for md_file in md_files:
        output_file = Path(output_dir) / f"{md_file.stem}.html"
        try:
            convert_md_to_html(str(md_file), str(output_file))
        except Exception as e:
            print(f"❌ 轉換失敗: {md_file.name} - {e}")
    
    print(f"✅ 批次轉換完成！輸出目錄: {output_dir}")

def main():
    """命令列介面"""
    if len(sys.argv) < 2:
        print("用法:")
        print("  單一檔案: python md_to_html.py <markdown檔案路徑> [輸出HTML路徑]")
        print("  批次轉換: python md_to_html.py --batch <目錄路徑> [輸出目錄]")
        print("\n範例:")
        print("  python md_to_html.py README.md")
        print("  python md_to_html.py README.md output.html")
        print("  python md_to_html.py --batch ./docs")
        print("  python md_to_html.py --batch ./docs ./output")
        return
    
    # 批次轉換模式
    if sys.argv[1] == '--batch':
        dir_path = sys.argv[2] if len(sys.argv) > 2 else '.'
        output_dir = sys.argv[3] if len(sys.argv) > 3 else None
        batch_convert(dir_path, output_dir)
    else:
        # 單一檔案轉換
        md_path = sys.argv[1]
        output_path = sys.argv[2] if len(sys.argv) > 2 else None
        
        if output_path is None:
            # 自動生成輸出檔案名稱
            output_path = f"{Path(md_path).stem}.html"
        
        try:
            convert_md_to_html(md_path, output_path)
        except Exception as e:
            print(f"❌ 轉換失敗: {e}")

if __name__ == "__main__":
    main()