from pathlib import Path

from docx import Document
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.oxml import OxmlElement
from docx.oxml.ns import qn
from docx.shared import Inches, Pt, RGBColor


TARGET = Path(r"C:\Users\liaoliusheng\Desktop\MATLAB到PLECS电力电子仿真学习经验.docx")
FALLBACK = Path(r"C:\Users\liaoliusheng\Desktop\MATLAB到PLECS电力电子仿真学习经验_补充示例版.docx")
BLACK = RGBColor(0, 0, 0)
SONG = "SimSun"


CONTENT = [
    ("title", "MATLAB到PLECS电力电子仿真学习经验"),
    (
        "body",
        "这份经验文档更像是一份给电赛新手看的学习路线，而不是一本软件说明书。对于准备全国大学生电子设计竞赛电源类赛题的同学来说，MATLAB/Simulink 和 PLECS 都值得学，但顺序很重要。我的建议是先用 MATLAB/Simulink 建立仿真的基本手感，再把同样的电力电子思路迁移到 PLECS。这样做的好处是心理负担小，视频资料多，遇到问题也更容易搜到相似案例。",
    ),
    (
        "body",
        "很多同学刚开始接触电力电子仿真时，会被一堆词吓住，比如开关频率、采样时间、闭环控制、PWM、PI 参数、PR 控制、dq 坐标变换、谐波和 THD。其实一开始不用急着全部听懂。更实际的做法是先跟着视频搭一个能运行的小电路，知道电源、开关、电感、电容、负载和示波器分别放在哪里，再慢慢理解每个名词背后的意思。只要先跑通一个模型，后面的学习就不会那么虚。",
    ),
    ("heading", "一、先用 MATLAB/Simulink 建立仿真手感"),
    (
        "body",
        "MATLAB/Simulink 的优势在于资料多、教程多、界面相对友好。刚开始不用追求复杂，也不用一上来就做完整闭环系统。先知道怎么打开库、怎么拖模块、怎么连线、怎么设置参数、怎么接 Scope 看波形，这些动作看似基础，却是后面所有电源仿真的底座。电赛备赛时间有限，越早把这些基本操作练顺，后面越不容易被软件本身卡住。",
    ),
    (
        "body",
        "如果完全没有 Simulink 基础，可以先看硬件光阴的《Matlab simulink建模与仿真视频教程》。这类视频不一定专门讲电力电子，但适合让新手熟悉模块、输入输出、Scope、子系统和基本运算。这个阶段的目标不是把一整套课程全部刷完，而是让自己打开 Simulink 时不再手忙脚乱。",
    ),
    (
        "body",
        "等界面和基本操作熟悉以后，可以再看西瓜粥西瓜粥的《电力电子仿真 MATLAB/Simulink 基础篇系列视频》。这类内容更贴近电源类题目，也更适合从普通建模过渡到电力电子电路。刚开始看时，不要急着记住所有参数，重点看老师是怎样把一个电路一步步搭起来，又是怎样通过波形判断模型有没有问题。",
    ),
    (
        "body",
        "Sophon-One 的电力电子系统建模实战也适合作为补充。他的视频更偏工程建模思路，会涉及 Simscape Electrical、系统建模、开关特性和控制设计。新手第一次看可能会觉得偏高阶，但可以把它当成方向预览。先知道 MATLAB/Simulink 不只是能画电路，还能做系统级分析、控制验证和参数调整，这个认识对后面准备电赛很有帮助。",
    ),
    ("heading", "二、例子不要散着学，先分成三条线"),
    (
        "body",
        "第一条线是单相系统。单相系统最适合入门，因为它的波形少、结构直观，调错时也比较容易看出问题。可以从单相桥式整流开始，看清楚交流输入经过整流以后怎样变成脉动直流，再去看单相逆变，理解直流母线、桥臂开关和交流输出之间的关系。等这些都熟了，再碰单相有源电力滤波器会舒服很多。单相 APF 听起来很复杂，但本质上仍然是先看电网电压、负载电流、补偿电流和电源电流之间的关系，不必第一天就钻进所有控制细节。",
    ),
    (
        "body",
        "单相方向可以搜索小老老师的“手把手教电力电子的 MATLAB 仿真系列”，尤其是单相桥式全控整流这类视频。它适合用来建立第一层直觉：电路拓扑是什么样，触发角或控制信号改变以后波形怎么变，示波器里每一条曲线代表什么。自己跟做时可以先只改一个参数，比如负载电阻、触发角或仿真时间，观察输出波形的变化。这样学出来的感觉，比只看一遍理论推导更扎实。",
    ),
    (
        "body",
        "第二条线是三相系统。三相比单相多了相序、线电压、相电压和三路电流，刚开始会显得乱，但它并不是另一个世界。可以先从三相不控整流或三相桥式整流开始，只观察 A、B、C 三相输入和直流侧输出，不急着上 dq 控制。等你能看懂三相整流，再去看三相逆变和三相并网，很多概念会自然接上。三相系统最重要的是先养成同时看三路波形的习惯，不要只盯着一条曲线。",
    ),
    (
        "body",
        "三相方向可以看小老老师关于三相二极管不控整流和 THD 测量的视频，也可以看微电探索家的单相半桥、单相全桥、三相逆变仿真视频。如果后面要碰并网、LCL 滤波器或 dq 控制，再去看 _zgj 的三相逆变器、三相 LCL 并网逆变器相关 PLECS 视频。这里要注意顺序：先看三相波形和主电路，再看控制框图，最后才看 dq 轴和并网细节。顺序反了，新手很容易觉得自己完全学不会。",
    ),
    (
        "body",
        "第三条线是电源赛题仿真搭建。电赛电源类题目常见的不是单独一个知识点，而是“指标加系统”的组合，比如 Buck、Boost、Buck-Boost、PFC、逆变、无线充电、APF 或组合电源。真正备赛时，不要把题目一上来想成完整工程，先把它拆成输入、主拓扑、控制目标、负载和观测指标。能先跑通一个最小模型，再一步步加闭环、保护和扰动测试，就已经进入了正确节奏。",
    ),
    (
        "body",
        "电源赛题方向可以重点看微电探索家的 Buck、Boost、Buck-Boost 的 Simulink 搭建视频，也可以看放鹤科技的 PLECS Buck 开环、Boost 闭环和 Buck-Boost 闭环视频。看这些视频时，不要只记住“这个模块叫什么”，而要跟着想：题目给了输入电压范围，模型里应该改哪里；题目要求输出稳定，应该看哪条波形；题目要求纹波小，应该改电感、电容还是控制参数。这样视频就不只是教程，而会变成赛题拆解的模板。",
    ),
    ("heading", "三、MATLAB 阶段最重要的是把一个模型讲明白"),
    (
        "body",
        "在 MATLAB/Simulink 阶段，模型高级不高级并不是最重要的。真正重要的是你能不能把自己搭出来的模型讲清楚。比如做一个 Buck 或 Boost 仿真，不要只说“我跑出来了”，而要能说清楚输入电压是多少，负载是多少，占空比改变以后输出电压为什么会变，电感电流为什么会有纹波，Scope 上每一条线代表什么。",
    ),
    (
        "body",
        "很多新手会把仿真当成截图任务，觉得只要跑出一张波形图就算完成。其实真正有价值的是调模型的过程。比如把负载改大，输出会不会掉；把电感改小，电流纹波会不会变大；把仿真时间设得太短，能不能看到稳态；把步长设置得不合适，波形会不会看起来很奇怪。愿意这样试，哪怕模型很简单，也比直接套一个复杂模板学得扎实。",
    ),
    (
        "body",
        "MATLAB/Simulink 还有一个好处，是它能让你比较自然地接触控制部分。电源类赛题最后往往绕不开闭环控制，但新手一听闭环就紧张。其实可以先把它理解得朴素一点：输出偏了，控制器就想办法把它拉回来。等你在 Simulink 里看到误差信号、PI 控制器、PWM 和输出波形之间的关系，闭环就不再只是书上的词。",
    ),
    (
        "body",
        "如果是单相例子，可以先讲清楚输入正弦波、整流输出、负载电流和滤波电容的作用。如果是三相例子，可以先讲清楚三相输入、整流桥、直流母线和电流谐波。如果是电源赛题例子，可以先讲清楚题目要求的输入范围、输出指标、功率等级和波形观察点。只要能把这些讲清楚，说明你已经不是在机械照抄模型，而是在理解模型。",
    ),
    ("heading", "四、什么时候从 MATLAB 扩展到 PLECS"),
    (
        "body",
        "当你已经能在 MATLAB/Simulink 里独立搭出简单的 Buck、Boost、整流或逆变电路，并且能看懂基本波形以后，就可以开始接触 PLECS 了。这个时候学 PLECS 会轻松很多，因为你已经知道仿真的基本逻辑：先有电路，再有参数，再有观测信号，最后通过波形判断模型有没有问题。",
    ),
    (
        "body",
        "PLECS 的优势在于它更聚焦电力电子。很多电源电路在 PLECS 里搭起来更直接，开关器件、电感电容、控制模块和 Scope 的关系也比较清楚。对于电赛备赛来说，PLECS 很适合做拓扑验证、参数扫查和控制策略预演。换句话说，MATLAB/Simulink 适合帮新手建立仿真的大框架，PLECS 则适合把电力电子题目做得更快、更贴近比赛中的电源系统。",
    ),
    (
        "body",
        "从 MATLAB 转到 PLECS 时，不需要把过去学的东西推翻。你可以把 MATLAB 阶段形成的习惯带过去：每搭一个模型都先确认输入、输出、负载和观测信号；每改一个参数都观察波形变化；每保存一个模型都写清楚它验证了什么。这样 PLECS 就不会变成另一个陌生软件，而只是你学习路线中的下一站。",
    ),
    ("heading", "五、PLECS 阶段用例子反推功能"),
    (
        "body",
        "PLECS 入门仍然建议先看视频。放鹤科技的《【PLECS教程】手把手教你学习PLECS仿真软件》很适合作为第一站，它会让你看到 PLECS 从空白界面到能运行模型的完整过程。这个阶段不要急着学高级控制，先把界面、元件、连线、参数和 Scope 看懂，比什么都重要。",
    ),
    (
        "body",
        "看完基础教程以后，可以继续看放鹤科技的 Buck、Boost、Buck-Boost 实战视频。Buck 开环适合建立信心，Boost 闭环适合第一次接触控制，Buck-Boost 的 C-Script 视频可以先当作进阶预览。新手第一次看不懂 C-Script 很正常，不要因此怀疑自己，只要先知道控制逻辑可以写进模型里，以后需要时再回来看就行。",
    ),
    (
        "body",
        "PLECS 里做单相例子时，可以把重点放在“波形是否符合直觉”。比如单相整流器先看输入电压和整流输出，单相逆变先看桥臂输出和负载电流，单相 APF 先看补偿前后的电源电流是否更接近正弦。这个阶段不需要把每个控制公式都背下来，先让自己知道模型里哪些地方属于主电路，哪些地方属于测量，哪些地方属于控制。",
    ),
    (
        "body",
        "PLECS 里做三相例子时，可以把重点放在“相序和坐标关系不要乱”。三相整流先看三相输入和直流侧输出，三相逆变先看三路 PWM 或三路调制波，再看三相输出电流。如果后续学习三相并网或 LCL 滤波器，可以先看 _zgj 的三相逆变器输出电流控制、dq 轴控制框图和三相 LCL 并网逆变器视频。刚开始只要知道它们解决的是“怎样让三相电流按目标走”这个问题就够了。",
    ),
    (
        "body",
        "PLECS 里做电源赛题例子时，可以按“最小模型、闭环模型、扰动模型、指标模型”四步慢慢加。比如一个 Boost 题目，第一步只跑通开环升压；第二步加电压闭环，让输出能跟随参考值；第三步改变输入电压或负载，看输出是否还能稳住；第四步再看纹波、响应时间和效率这类指标。这样搭出来的模型不一定一开始就漂亮，但它很适合比赛，因为每一步都知道自己在验证什么。",
    ),
    (
        "body",
        "如果题目接近 2025 年单相有源电力滤波器这类方向，也不要一上来就把 APF 当成大怪题。可以先拆成三件事：负载造成了什么样的畸变电流，补偿支路需要注入什么样的电流，补偿以后电源侧电流有没有变好。等这三件事在波形上能看懂，再去细化 PR 控制、谐波提取、滤波器参数和评价指标。这样做会比直接打开一个完整大模型轻松得多。",
    ),
    ("heading", "六、视频应该怎么用，而不是怎么收藏"),
    (
        "body",
        "不管是 MATLAB 视频还是 PLECS 视频，都不要只收藏不动手。一个视频真正看完的标志，不是进度条走到最后，而是你能不能在自己电脑上复现一个简化模型。哪怕和视频里不完全一样也没关系，只要能运行、能看到波形、能改参数，就已经有用了。",
    ),
    (
        "body",
        "比较舒服的看法是“看一小段，停下来做一小段”。老师拖了一个电源模块，你就暂停也拖一个；老师接了 Scope，你也接一个；老师改了负载，你也试着改。这样看视频会慢一些，但学到的是自己的操作经验，而不是别人的演示过程。",
    ),
    (
        "body",
        "尤其是电赛备赛，最后能帮上忙的不是你看过多少教程，而是你手里有没有几个能直接打开的模型。一个 MATLAB 的 Buck 模型，一个 Simulink 的单相整流模型，一个 Simulink 的三相整流或三相逆变模型，一个 PLECS 的 Boost 闭环模型，一个 PLECS 的单相 APF 或三相逆变模型，这些文件比一长串收藏夹更有价值。比赛前真正能救急的，往往就是这些自己亲手跑过的小模型。",
    ),
    ("heading", "七、一条比较稳的学习路线"),
    (
        "body",
        "如果时间还比较充裕，可以先用一周熟悉 MATLAB/Simulink 的基本操作，不用追求电路复杂，只要能搭模型、连线、看 Scope。第二周开始看 MATLAB/Simulink 的电力电子仿真视频，重点做 Buck、Boost、单相整流和三相整流。第三周再开始接触 PLECS，先跟着放鹤科技跑通一个 PLECS 模型。第四周以后，再根据赛题方向去看 PLECS 的闭环、逆变、PID、PR 控制、APF 或三相并网相关视频。",
    ),
    (
        "body",
        "如果时间比较紧，也不要试图把所有视频都刷完。可以先选一个 MATLAB/Simulink 电源仿真视频和一个 PLECS 入门视频，各自跟做一个模型；再补一个单相例子、一个三相例子和一个电源赛题例子。只要这三类例子都能跑起来，你就已经有了比较完整的仿真框架。后面遇到具体题目，再按需要补视频和补理论，会比从零开始慌乱搜索更稳。",
    ),
    (
        "body",
        "这条路线的核心不是 MATLAB 和 PLECS 谁更好，而是先用资料更多、上手更温和的 MATLAB/Simulink 帮新手建立信心，再用更聚焦电力电子的 PLECS 提高建模效率。先会看波形，再学换工具；先能讲清楚简单模型，再去碰复杂控制。这样学起来没那么吓人，也更适合电赛这种时间紧、任务杂、需要快速试错的场景。",
    ),
    ("heading", "八、推荐先搜索的 B 站视频"),
    (
        "body",
        "MATLAB/Simulink 基础方向，可以先搜硬件光阴的《Matlab simulink建模与仿真视频教程》，适合补基本操作；再搜西瓜粥西瓜粥的《电力电子仿真 MATLAB/Simulink 基础篇系列视频》，适合从普通 Simulink 操作过渡到电力电子仿真；还可以看 Sophon-One 的《电力电子专题-电力电子系统的仿真建模实战》，用来了解工程化建模思路。",
    ),
    (
        "body",
        "单相和三相例子方向，可以搜小老老师的“手把手教电力电子的 MATLAB 仿真系列”。其中单相桥式全控整流适合入门，三相二极管不控整流和 THD 测量适合认识三相系统与谐波。微电探索家的单相半桥、单相全桥、三相逆变仿真视频，也适合用来把单相和三相逆变的结构串起来。",
    ),
    (
        "body",
        "电源赛题搭建方向，可以搜微电探索家的 Buck、Boost、Buck-Boost 的 Simulink 仿真视频，重点看开环、闭环、双闭环和 PI 参数调节是怎样一步步加进去的。PLECS 方向可以先看放鹤科技的入门教程，再看他的 Buck 开环、Boost 闭环和 Buck-Boost 闭环实战。如果后续做 APF、逆变或并网方向，再去看 _zgj 的比例谐振控制器、三相逆变器和三相 LCL 并网逆变器相关视频。",
    ),
    (
        "body",
        "这些视频的作用不是替代你思考，而是帮你更快进入状态。真正的经验来自你自己暂停、跟做、跑错、修改、再运行的过程。只要愿意从一个简单模型开始，一点点把 MATLAB/Simulink 和 PLECS 串起来，电力电子仿真就不会像一座突然压下来的大山，而会变成一条可以慢慢走通的路。",
    ),
]


def set_run_song_black(run, size=None, bold=None):
    run.font.name = SONG
    rpr = run._element.get_or_add_rPr()
    rfonts = rpr.rFonts
    if rfonts is None:
        rfonts = OxmlElement("w:rFonts")
        rpr.append(rfonts)
    for key in ("ascii", "hAnsi", "eastAsia", "cs"):
        rfonts.set(qn(f"w:{key}"), SONG)
    if size is not None:
        run.font.size = Pt(size)
    if bold is not None:
        run.bold = bold
    run.font.color.rgb = BLACK


def set_style_song_black(style, size, bold=False, before=0, after=0, line=1.25):
    style.font.name = SONG
    rpr = style._element.get_or_add_rPr()
    rfonts = rpr.rFonts
    if rfonts is None:
        rfonts = OxmlElement("w:rFonts")
        rpr.append(rfonts)
    for key in ("ascii", "hAnsi", "eastAsia", "cs"):
        rfonts.set(qn(f"w:{key}"), SONG)
    style.font.size = Pt(size)
    style.font.bold = bold
    style.font.color.rgb = BLACK
    style.paragraph_format.space_before = Pt(before)
    style.paragraph_format.space_after = Pt(after)
    style.paragraph_format.line_spacing = line


def clear_header_footer(section):
    for part in (section.header, section.footer):
        for p in part.paragraphs:
            p.text = ""
            p.paragraph_format.space_before = Pt(0)
            p.paragraph_format.space_after = Pt(0)


def setup_doc():
    doc = Document()
    section = doc.sections[0]
    section.page_width = Inches(8.5)
    section.page_height = Inches(11)
    section.top_margin = Inches(0.9)
    section.bottom_margin = Inches(0.9)
    section.left_margin = Inches(0.95)
    section.right_margin = Inches(0.95)
    section.header_distance = Inches(0.35)
    section.footer_distance = Inches(0.35)
    clear_header_footer(section)

    set_style_song_black(doc.styles["Normal"], 11, before=0, after=6, line=1.32)
    set_style_song_black(doc.styles["Heading 1"], 14.5, bold=True, before=14, after=7, line=1.22)
    set_style_song_black(doc.styles["Heading 2"], 13, bold=True, before=10, after=5, line=1.22)
    return doc


def add_title(doc, text):
    p = doc.add_paragraph()
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    p.paragraph_format.space_before = Pt(12)
    p.paragraph_format.space_after = Pt(14)
    p.paragraph_format.line_spacing = 1.2
    run = p.add_run(text)
    set_run_song_black(run, size=18, bold=True)


def add_heading(doc, text):
    p = doc.add_heading(text, level=1)
    for run in p.runs:
        set_run_song_black(run, size=14.5, bold=True)


def add_para(doc, text):
    p = doc.add_paragraph()
    p.paragraph_format.first_line_indent = Pt(22)
    p.paragraph_format.space_before = Pt(0)
    p.paragraph_format.space_after = Pt(6)
    p.paragraph_format.line_spacing = 1.32
    run = p.add_run(text)
    set_run_song_black(run, size=11, bold=False)


def build():
    doc = setup_doc()
    for kind, text in CONTENT:
        if kind == "title":
            add_title(doc, text)
        elif kind == "heading":
            add_heading(doc, text)
        else:
            add_para(doc, text)

    for section in doc.sections:
        clear_header_footer(section)

    try:
        doc.save(TARGET)
        print(TARGET)
    except PermissionError:
        doc.save(FALLBACK)
        print(FALLBACK)


if __name__ == "__main__":
    build()
