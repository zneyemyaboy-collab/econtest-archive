from __future__ import annotations

from copy import deepcopy
from pathlib import Path

from docx import Document
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.oxml.ns import qn
from docx.shared import Inches, Pt
from docx.text.paragraph import Paragraph


SOURCE = Path(r"C:\Users\liaoliusheng\Desktop\B5-1组论文.docx")
OUTPUT = Path(r"C:\Users\liaoliusheng\Desktop\B5-1组论文_修改版.docx")
FLOWCHART = Path(r"C:\Users\liaoliusheng\Desktop\2026年电赛A题\tmp\docx_tools\program_flowchart.png")


THEORY_CONTENT: list[tuple[str, str]] = [
    ("h2", "1、系统组成与能量传递"),
    (
        "body",
        "本系统将频率为50 Hz、有效值为36 V的单相交流电，先经单相PWM整流级变换为稳定直流母线电压，再由三相两电平逆变桥和输出滤波器产生三相对称交流电。当前控制目标为直流母线60 V，逆变输出线电压32 V，可在30 Hz与60 Hz两种频率下运行。整流侧承担功率因数校正和母线能量平衡，逆变侧承担输出频率生成及三相线电压稳幅，两级控制通过直流母线耦合。",
    ),
    (
        "body",
        "额定负载为三相对称电阻负载，输出功率因数近似为1。当线电压为32 V、线电流为2 A时，输出有功功率约为110.9 W。按照效率不低于95%、输入功率因数不低于0.98估算，输入电流有效值约为3.31 A，峰值约为4.68 A。程序将网侧电流参考矢量峰值限制为7 A，既覆盖额定和动态工况，又为过载及保护保留裕量。",
    ),
    (
        "eq",
        "Pₒ=√3UₒIₒcosφₒ≈110.9 W；Pᵢ=Pₒ/η≈116.7 W；Iᵢ=Pᵢ/(Uᵢcosφᵢ)≈3.31 A",
    ),
    ("h2", "2、单相PFC整流控制原理"),
    (
        "body",
        "整流侧采用“直流母线电压外环＋网侧电流内环”的双闭环结构。SOGI-PLL从网侧电压中提取正交基波和相位，母线电压先进行10 ms块平均，以抑制单相功率传递固有的100 Hz二倍频纹波，再送入PI控制器得到有功电流峰值指令。母线给定从启动瞬间的实测值按60 V/s斜率上升至目标值，可减小大误差阶跃造成的积分累积和母线过冲。",
    ),
    (
        "body",
        "为实现输入功率因数调节，将电流参考分解为有功分量和无功分量。功率因数指令为1时，无功分量为零，网侧电流与基波电压同相；降低功率因数指令时，按给定方向叠加正交无功分量，并在7 A矢量圆内限幅，避免低功率因数时电流参考无限增大。",
    ),
    (
        "eq",
        "iₛ*=iₚ*cosθ+i_q*sinθ，i_q*=iₚ*tanφ，tanφ=√(1−PF_cmd²)/PF_cmd",
    ),
    (
        "body",
        "电流内环采用准比例谐振控制器。基波QPR在50 Hz处提供较高增益，实现对正弦电流参考的无静差跟踪；同时并联3、5、7次谐振支路，补偿死区、采样延迟和电网畸变引入的低次谐波。控制器输出与网侧电压前馈叠加后，除以实测母线电压进行逐拍归一化，并加入电流方向相关的死区补偿，最终将调制波限制在±0.95的线性范围内。",
    ),
    (
        "eq",
        "G_QPR,h(s)=Kₚ,h+[2Kᵣ,hωc,h s]/[s²+2ωc,h s+(hω₀)²]，h=1，3，5，7",
    ),
    (
        "eq",
        "m=[uₛ−uᵢ]/Udc，−0.95≤m≤0.95",
    ),
    ("h2", "3、三相逆变电压闭环原理"),
    (
        "body",
        "三相逆变侧采用静止αβ坐标系电压闭环。三相三线系统满足u_ab+u_bc+u_ca=0，因此只需采集u_ab、u_bc两路线电压，即可重构第三路线电压以及αβ反馈量。该方法减少了采样通道，同时避免使用不可观测的零序相电压作为闭环反馈。",
    ),
    (
        "eq",
        "u_ca=−(u_ab+u_bc)，vα=(2u_ab+u_bc)/3，vβ=u_bc/√3",
    ),
    (
        "body",
        "内部数字振荡器产生30 Hz或60 Hz正序三相基准。线电压有效值目标先换算为相电压峰值，乘以软启动系数后形成αβ正交参考。两轴分别采用中心频率随输出频率切换的QPR控制器，控制量由电压基准前馈与QPR误差修正量相加得到，再经矢量限幅、SVPWM零序注入和占空比限幅，输出到HRTIM的F、D、C三组互补桥臂。",
    ),
    (
        "eq",
        "Vph,pk*=√(2/3)Uₒ*·r(t)，uα*=vα*+KinvG_QPR(s)(vα*−vα)，uβ*=vβ*+KinvG_QPR(s)(vβ*−vβ)",
    ),
    (
        "body",
        "SVPWM线性区内可获得的基波线电压有效值上限近似为Udc/√2。母线为60 V时理论上限约42.4 V，高于32 V目标值，能为器件压降、死区和负载突变保留足够调节裕量。程序还按实测母线电压动态限制参考矢量，母线短时下跌时先减小调制指令，避免进入深度过调制。",
    ),
    (
        "eq",
        "Uₒ,max≈Udc/√2=60/√2≈42.4 V",
    ),
    ("h2", "4、输出稳定性与动态调节"),
    (
        "body",
        "负载由0.2 A变化到2.0 A时，输出功率阶跃首先由直流母线电容提供或吸收，随后母线电压外环改变网侧有功电流，使整流输入功率与逆变输出功率重新平衡；逆变电压QPR则直接补偿滤波器压降和负载扰动。30 Hz工况采用1 s线性幅值缓升，使预接电阻负载的电流近似由0 A平滑上升至2 A；60 Hz工况保留0.08 s一阶软启动，以兼顾启动冲击和响应速度。",
    ),
    (
        "body",
        "当甩负载导致母线瞬时上升时，逐拍母线电压判据会在达到动态目标以上3 V时清除电压PI储能并将网侧电流指令快速拉至零，待母线回落后再恢复闭环。负载调整率和输入电压调整率均以线电压有效值计算；通过母线前馈、αβ双轴QPR和SVPWM线性区约束，使31～41 V输入变化以及0.2～2.0 A负载变化对32 V输出的影响最小。",
    ),
    (
        "eq",
        "S_I=|Uₒ₂−Uₒ₁|/Uₒ₁×100%；S_U=|Uₒ₂−Uₒ₁|/Uₒ₁×100%",
    ),
    ("h2", "5、提高效率的措施"),
    (
        "body",
        "系统损耗主要由MOSFET导通损耗、开关损耗、滤波电感铜损与磁芯损耗、驱动及辅助电源损耗构成。器件选型应优先采用低导通电阻、低栅极电荷的100 V MOSFET和低损耗磁性器件，并通过足够的栅极驱动电流缩短开关过渡时间。额定工况下应重点核算Pcond≈I_rms²RDS(on)以及Psw≈UdsId(tr+tf)fs/2，效率计算还必须计入控制与辅助电源耗能。",
    ),
    (
        "body",
        "固件采用20 kHz HRTIM互补PWM和约400 ns死区，在保证上下管不直通的前提下减小无效换流时间；死区补偿降低过零畸变及额外无功电流。三相侧采用SVPWM提高母线利用率，整流侧通过功率因数校正减小同等有功功率下的输入电流。ADC触发点根据整流和三相桥全部开关沿动态选择最大无开关间隙的中点，减少采样噪声导致的无效调节和环流。最终效率需在36 V输入、32 V/2 A输出条件下用功率分析仪实测确认。",
    ),
]


PROGRAM_CONTENT: list[tuple[str, str]] = [
    ("h2", "1、软件总体结构"),
    (
        "body",
        "软件采用“前台主循环＋20 kHz同步控制中断”的分层结构。主循环负责按键扫描、菜单刷新、运行状态机、VREFINT慢速更新和ADC活性看门狗；高实时性的采样换算、锁相、整流双闭环、三相逆变电压环、PWM更新和保护判断均在ADC同步完成回调触发的控制中断中执行。这样可避免显示与交互任务占用控制时序，保证每个开关周期只更新一次控制量。",
    ),
    ("image", ""),
    ("caption", "图7 软件主程序与20 kHz控制中断流程图"),
    ("h2", "2、同步采样、标定与测量"),
    (
        "body",
        "HRTIM Timer A的CMP3事件产生TRG1，同步触发五个ADC并以DMA循环方式更新采样缓冲区。ADC1采集网侧电压，ADC2采集网侧电流，ADC3采集直流母线电压，ADC4、ADC5分别采集逆变线电压u_ab、u_bc；u_ca由瞬时量u_ca=−(u_ab+u_bc)重构。只有ADC1～ADC3在同一拍均完成后才进入Control_UpdateISR，避免控制器使用跨周期数据。",
    ),
    (
        "body",
        "上电后先在PWM未投入时逐通道完成零偏校准，交流量均先转为浮点数再减去实测偏置，避免无符号下溢。ADC4的第二转换序列采集芯片内部VREFINT，1024点平均后在主循环中计算实际VDDA，并经慢速低通更新ADC4、ADC5的伏/码比例；ADC1～ADC3仍使用原有固定参考，因而该补偿只修正三相线电压反馈，不改变已标定的整流侧采样链路。",
    ),
    (
        "eq",
        "VDDA=VREFINT_CAL_VREF×VREFINT_CAL/VREFINT_DATA",
    ),
    (
        "body",
        "网侧电压、电流和三路线电压采用RMS窗口计算，母线电压采用平均值显示；有功功率由u_s·i_s块平均得到，并与电压、电流有效值共同计算实测输入功率因数。PWM比较值更新后，程序重新收集整流桥和三相桥的开关沿，将下一拍ADC触发点放在最大无开关间隙的中点，以降低开关噪声对闭环的影响。",
    ),
    ("h2", "3、整流侧控制程序"),
    (
        "body",
        "系统启动时初始化50 Hz SOGI-PLL、母线PI、基波QPR及3、5、7次谐波QPR。控制中断先更新10 ms母线块平均和快速母线前馈量，再根据功率因数指令计算有功、无功电流分量。母线PI的输出上下限随功率因数和7 A电流矢量限制动态更新，防止低功率因数或限流状态下积分饱和。电流误差经多谐振QPR后与网侧电压前馈组合，加入死区补偿并限幅，最后由HRTIM Timer E、Timer A生成整流全桥PWM。",
    ),
    (
        "body",
        "整流停机时，程序持续复位母线PI及各QPR历史状态，并令软启动基准跟踪实测母线电压；重新投入时，电压基准从当前值平滑上升。若甩负载使母线电压超过动态目标3 V，则立即清除PI储能、复位电流QPR并将有功和无功电流指令置零，母线回落至目标以上0.5 V以内后再恢复正常调节。",
    ),
    ("h2", "4、三相逆变控制程序"),
    (
        "body",
        "逆变器内部振荡器根据30 Hz或60 Hz档位更新相位，频率切换时同步重算α、β轴QPR系数并清除旧状态。30 Hz采用1 s线性幅值斜坡，60 Hz采用0.08 s一阶软启动。程序由u_ab、u_bc重构αβ反馈，先进行幅值和相关极性自检，只有闭环已请求且反馈确认有效时才注入QPR修正；未确认或开环运行时保持纯基准前馈并持续清零QPR，防止带着历史积分突然切环。",
    ),
    (
        "body",
        "两轴控制输出在实测母线电压决定的SVPWM线性区内进行矢量限幅，若本拍发生饱和，则回滚QPR谐振状态，避免限幅后继续积累。最终αβ指令经SVPWM转换为a、b、c三相占空比，分别写入HRTIM F、D、C三组互补输出。逆变启动前先预装载50%占空比并检查母线电压是否具备调制裕量，随后同步更新并一次性使能六路PWM。",
    ),
    ("h2", "5、人机交互、软启动与保护"),
    (
        "body",
        "LCD菜单设置为整流运行页、目标参数页、三相逆变页和系统总览页。用户可设置母线目标、输入功率因数、三相线电压目标，并在逆变停机时切换30/60 Hz；逆变运行中可切换开环和闭环以完成采样标定与闭环验收。页面同时显示三路线电压有效值、开闭环状态、反馈确认状态和故障码，便于现场调试。",
    ),
    (
        "body",
        "保护逻辑采用“先封波、后锁存状态”的顺序。软件逐拍检测网侧过流、母线70 V过压、逆变母线欠压、输出线电压过高、ADC到轨、反馈丢失、QPR持续饱和、占空比非法、DMA故障和采样帧超时；任一故障成立时立即通过HRTIM的ODISR封锁全部功率输出，并保存第一次故障原因。COMP4至HRTIM Fault2的异步硬件过流通道已在工程中预留，但必须完成实物接线、阈值和极性验证后才能启用；软件保护不能替代门极驱动级的亚微秒短路保护。",
    ),
]


def find_paragraph(document: Document, exact_text: str) -> Paragraph:
    for paragraph in document.paragraphs:
        if paragraph.text.strip() == exact_text:
            return paragraph
    raise RuntimeError(f"未找到段落：{exact_text}")


def next_paragraph(document: Document, paragraph: Paragraph) -> Paragraph:
    paragraphs = document.paragraphs
    for index, candidate in enumerate(paragraphs):
        if candidate._p is paragraph._p:
            return paragraphs[index + 1]
    raise RuntimeError(f"无法定位下一段：{paragraph.text}")


def remove_numbering(paragraph: Paragraph) -> None:
    ppr = paragraph._p.get_or_add_pPr()
    num_pr = ppr.find(qn("w:numPr"))
    if num_pr is not None:
        ppr.remove(num_pr)


def copy_run_properties(source_run, target_run) -> None:
    if source_run is None or source_run._r.rPr is None:
        return
    target_run._r.insert(0, deepcopy(source_run._r.rPr))


def replace_text(paragraph: Paragraph, text: str, template_run=None) -> None:
    for child in list(paragraph._p):
        if child.tag != qn("w:pPr"):
            paragraph._p.remove(child)
    run = paragraph.add_run(text)
    copy_run_properties(template_run, run)


def clone_empty_paragraph(template: Paragraph, boundary: Paragraph) -> Paragraph:
    new_p = deepcopy(template._p)
    for child in list(new_p):
        if child.tag != qn("w:pPr"):
            new_p.remove(child)
    boundary._p.addprevious(new_p)
    return Paragraph(new_p, boundary._parent)


def insert_text_paragraph(
    boundary: Paragraph,
    template: Paragraph,
    text: str,
    *,
    equation: bool = False,
    keep_with_next: bool = False,
) -> Paragraph:
    paragraph = clone_empty_paragraph(template, boundary)
    remove_numbering(paragraph)
    run = paragraph.add_run(text)
    copy_run_properties(template.runs[0] if template.runs else None, run)
    paragraph.paragraph_format.keep_with_next = keep_with_next

    if equation:
        paragraph.alignment = WD_ALIGN_PARAGRAPH.CENTER
        paragraph.paragraph_format.first_line_indent = Pt(0)
        paragraph.paragraph_format.left_indent = Pt(0)
        paragraph.paragraph_format.right_indent = Pt(0)
        run.font.name = "Cambria Math"
        run.font.size = Pt(11.5)
        run._element.get_or_add_rPr().rFonts.set(qn("w:eastAsia"), "Cambria Math")
    return paragraph


def insert_image_paragraph(boundary: Paragraph, template: Paragraph) -> Paragraph:
    paragraph = clone_empty_paragraph(template, boundary)
    remove_numbering(paragraph)
    paragraph.alignment = WD_ALIGN_PARAGRAPH.CENTER
    paragraph.paragraph_format.first_line_indent = Pt(0)
    paragraph.paragraph_format.left_indent = Pt(0)
    paragraph.paragraph_format.right_indent = Pt(0)
    paragraph.paragraph_format.keep_with_next = True
    paragraph.add_run().add_picture(str(FLOWCHART), width=Inches(6.2))
    return paragraph


def delete_between(start: Paragraph, end: Paragraph) -> None:
    element = start._p.getnext()
    while element is not None and element is not end._p:
        next_element = element.getnext()
        element.getparent().remove(element)
        element = next_element


def insert_content(
    boundary: Paragraph,
    content: list[tuple[str, str]],
    heading_template: Paragraph,
    body_template: Paragraph,
    image_template: Paragraph,
    caption_template: Paragraph,
) -> None:
    for kind, text in content:
        if kind == "h2":
            paragraph = insert_text_paragraph(
                boundary, heading_template, text, keep_with_next=True
            )
            paragraph.paragraph_format.keep_with_next = True
        elif kind == "body":
            insert_text_paragraph(boundary, body_template, text)
        elif kind == "eq":
            insert_text_paragraph(boundary, body_template, text, equation=True)
        elif kind == "image":
            insert_image_paragraph(boundary, image_template)
        elif kind == "caption":
            paragraph = insert_text_paragraph(
                boundary, caption_template, text, keep_with_next=False
            )
            paragraph.alignment = WD_ALIGN_PARAGRAPH.CENTER
            paragraph.paragraph_format.first_line_indent = Pt(0)
            paragraph.paragraph_format.left_indent = Pt(0)
            paragraph.paragraph_format.right_indent = Pt(0)
            if paragraph.runs:
                paragraph.runs[0].bold = True
        else:
            raise RuntimeError(f"未知内容类型：{kind}")


def main() -> None:
    if not SOURCE.exists():
        raise FileNotFoundError(SOURCE)
    if not FLOWCHART.exists():
        raise FileNotFoundError(FLOWCHART)

    document = Document(str(SOURCE))

    theory_heading = find_paragraph(document, "系统理论分析")
    circuit_heading = find_paragraph(document, "三、电路设计")
    program_heading = find_paragraph(document, "程序设计")
    test_heading = find_paragraph(document, "五、测试方案与测试结果")

    old_theory_h2 = find_paragraph(document, "1、AC-AC变换电路拓扑")
    old_theory_body = next_paragraph(document, old_theory_h2)
    old_program_intro = find_paragraph(
        document, "AC-AC变换电路并联运行系统的主程序流程图如图7所示。"
    )
    old_program_image = next_paragraph(document, old_program_intro)
    old_program_caption = find_paragraph(document, "图7 主程序流程图")

    theory_heading_run = theory_heading.runs[0] if theory_heading.runs else None
    program_heading_run = program_heading.runs[0] if program_heading.runs else None

    delete_between(theory_heading, circuit_heading)
    delete_between(program_heading, test_heading)

    remove_numbering(theory_heading)
    replace_text(theory_heading, "二、系统理论分析", theory_heading_run)
    theory_heading.paragraph_format.keep_with_next = True

    remove_numbering(program_heading)
    replace_text(program_heading, "四、程序设计", program_heading_run)
    program_heading.paragraph_format.keep_with_next = True

    insert_content(
        circuit_heading,
        THEORY_CONTENT,
        old_theory_h2,
        old_theory_body,
        old_program_image,
        old_program_caption,
    )
    insert_content(
        test_heading,
        PROGRAM_CONTENT,
        old_theory_h2,
        old_theory_body,
        old_program_image,
        old_program_caption,
    )

    document.core_properties.title = "2026年全国大学生电子设计竞赛A题设计报告"
    document.core_properties.subject = "AC-AC变换电路：系统理论分析与程序设计"
    document.save(str(OUTPUT))
    print(OUTPUT)


if __name__ == "__main__":
    main()
