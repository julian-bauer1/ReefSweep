import 'package:flutter/material.dart';
import 'package:flutter_test/flutter_test.dart';

void main() {
  testWidgets('The ReefSweep white logo is bundled and decodes', (tester) async {
    await tester.pumpWidget(const MaterialApp(
      home: Scaffold(body: Center(child: ImageLogoTest())),
    ));
    await tester.pumpAndSettle();
    expect(find.byType(Image), findsOneWidget);
    expect(tester.takeException(), isNull);
  });
}

class ImageLogoTest extends StatelessWidget {
  const ImageLogoTest({super.key});

  @override
  Widget build(BuildContext context) {
    return Image.asset('assets/branding/reefsweep_white.png',
      width: 120, height: 120, fit: BoxFit.contain);
  }
}
